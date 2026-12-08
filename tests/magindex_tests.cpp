#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>
#include <SQLiteCpp/Database.h>
#include <zlib.h>

#include "api/api_interface.h"
#include "processor/scryfall_processor.h"
#include "storage/card_chunk_storage.h"
#include "storage/sqlite/sqlite_storage.h"

namespace {
    using json = nlohmann::json;
    using magindex::types::OracleCard;
    using magindex::types::OracleSet;
    using magindex::types::Printing;

    class TestFailure final : public std::runtime_error {
    public:
        using std::runtime_error::runtime_error;
    };

    void Require(bool condition, std::string_view message) {
        if (!condition)
            throw TestFailure(std::string(message));
    }

    class TemporaryDirectory {
    public:
        TemporaryDirectory() {
            static std::uint64_t sequence = 0;
            const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
            path_ = std::filesystem::temp_directory_path() /
                    ("magindex-tests-" + std::to_string(stamp) + "-" + std::to_string(++sequence));
            std::filesystem::create_directories(path_);
        }

        ~TemporaryDirectory() {
            std::error_code ignored;
            std::filesystem::remove_all(path_, ignored);
        }

        const std::filesystem::path& Path() const noexcept { return path_; }

    private:
        std::filesystem::path path_;
    };

    json CardRecord(std::string printingId, std::string oracleId, std::string name,
                    std::string setId, std::string setCode, std::string rarity) {
        return {
            {"object", "card"},
            {"id", std::move(printingId)},
            {"oracle_id", std::move(oracleId)},
            {"name", std::move(name)},
            {"layout", "normal"},
            {"lang", "en"},
            {"released_at", "2024-03-15"},
            {"set_id", std::move(setId)},
            {"set", std::move(setCode)},
            {"set_name", "Test Set"},
            {"set_type", "expansion"},
            {"collector_number", "1"},
            {"border_color", "black"},
            {"rarity", std::move(rarity)},
            {"cmc", 2.0},
            {"colors", json::array({"R"})},
            {"color_identity", json::array({"R"})},
            {"mana_cost", "{1}{R}"},
            {"type_line", "Creature — Dragon"},
            {"power", "2"},
            {"toughness", "2"},
            {"oracle_text", "Flying"},
            {"keywords", json::array({"Flying"})},
            {"legalities", {{"commander", "legal"}}}
        };
    }

    void WriteJsonl(const std::filesystem::path& path, const std::vector<json>& records) {
        std::ofstream output(path, std::ios::binary);
        Require(static_cast<bool>(output), "could not create JSONL fixture");
        for (const auto& record : records)
            output << record.dump() << '\n';
        Require(static_cast<bool>(output), "could not write JSONL fixture");
    }

    void WriteGzipJsonl(const std::filesystem::path& path, const std::vector<json>& records) {
        gzFile output = gzopen(path.string().c_str(), "wb");
        Require(output != nullptr, "could not create gzip fixture");
        for (const auto& record : records) {
            const std::string line = record.dump() + "\n";
            const int written = gzwrite(output, line.data(), static_cast<unsigned>(line.size()));
            if (written != static_cast<int>(line.size())) {
                gzclose(output);
                throw TestFailure("could not write gzip fixture");
            }
        }
        Require(gzclose(output) == Z_OK, "could not close gzip fixture cleanly");
    }

    OracleSet MakeSet(std::string id, std::string code, std::string name = "Test Set") {
        return OracleSet{
            id,
            code,
            name,
            std::chrono::year_month_day{
                std::chrono::year{2024}, std::chrono::month{3}, std::chrono::day{15}},
            "expansion"
        };
    }

    OracleCard MakeCard(std::string oracleId, std::string name, std::string printingId,
                        const OracleSet& set, std::string rarity = "rare") {
        OracleCard card;
        card.OracleId = std::move(oracleId);
        card.Name = std::move(name);
        card.Layout = "normal";
        card.Cmc = 2.0F;
        card.Colors = static_cast<magindex::types::Colors>(magindex::types::Red);
        card.ColorIdentity = card.Colors;
        card.ManaCost = "{1}{R}";
        card.TypeLine = "Creature — Dragon";
        card.Power = "2";
        card.Toughness = "2";
        card.OracleText = "Flying";
        card.Keywords = {"Flying"};
        card.Legalities.emplace("commander", "legal");

        Printing printing;
        printing.Id = std::move(printingId);
        printing.Language = "en";
        printing.CollectorNumber = "1";
        printing.BorderColor = "black";
        printing.Rarity = std::move(rarity);
        printing.SetId = set.Id;
        printing.SetCode = set.Code;
        printing.SetName = set.Name;
        printing.SetType = set.Type;
        card.Printings.push_back(std::move(printing));
        return card;
    }

    magindex::storage::CardChunk MakeChunk(const std::vector<OracleSet>& sets,
                                            const std::vector<OracleCard>& cards) {
        magindex::storage::CardChunk chunk;
        for (const auto& set : sets)
            chunk.Sets.emplace(set.Id, set);
        for (const auto& card : cards)
            chunk.cards.emplace(card.OracleId, card);
        return chunk;
    }

    void TestProcessorReadsAndFiltersJsonl() {
        TemporaryDirectory temporary;
        const auto path = temporary.Path() / "cards.jsonl.gz";
        const auto first = CardRecord("printing-a", "oracle-shared", "Shared Dragon",
                                      "set-a", "seta", "rare");
        const auto second = CardRecord("printing-b", "oracle-shared", "Shared Dragon",
                                       "set-b", "setb", "mythic");
        WriteGzipJsonl(path, {first, second});

        magindex::processor::ScryfallProcessor processor;
        std::map<std::string, OracleCard> cards;
        std::map<std::string, OracleSet> sets;
        processor.ProcessTotalReset(path, cards, sets);

        Require(cards.size() == 1, "printings with one Oracle ID should group into one card");
        Require(cards.at("oracle-shared").Printings.size() == 2,
                "both printings should be retained on the grouped card");
        Require(sets.size() == 2, "sets should be collected from parsed printings");

        std::map<std::string, OracleCard> filteredCards;
        std::map<std::string, OracleSet> filteredSets;
        processor.ProcessSetsPatch(path, filteredCards, filteredSets, {"set-b"});
        Require(filteredCards.size() == 1, "set filter should retain matching Oracle cards");
        Require(filteredCards.at("oracle-shared").Printings.size() == 1,
                "set filter should exclude printings from other sets");
        Require(filteredCards.at("oracle-shared").Printings.front().SetId == "set-b",
                "filtered printing should belong to the requested set");
        Require(filteredSets.size() == 1 && filteredSets.contains("set-b"),
                "set filter should collect only the requested set");
    }

    void TestProcessorReportsMalformedLine() {
        TemporaryDirectory temporary;
        const auto path = temporary.Path() / "malformed.jsonl";
        WriteJsonl(path, {CardRecord("printing-a", "oracle-a", "Alpha", "set-a", "seta", "rare"), json::array()});

        magindex::processor::ScryfallProcessor processor;
        std::map<std::string, OracleCard> cards;
        std::map<std::string, OracleSet> sets;
        bool includedPathAndLine = false;
        try {
            processor.ProcessTotalReset(path, cards, sets);
        } catch (const std::runtime_error& error) {
            const std::string message = error.what();
            includedPathAndLine = message.find(path.string()) != std::string::npos &&
                                  message.find("line 2") != std::string::npos;
        }
        Require(includedPathAndLine, "malformed JSONL error should name its source path and line");
    }

    void TestStorageQueryPaginationAndPatchRollback() {
        using namespace magindex::types;
        using magindex::storage::SQLiteStorage;

        SQLiteStorage storage(std::filesystem::path(":memory:"));
        const OracleSet setA = MakeSet("set-a", "seta", "Alpha Set");
        const OracleSet setB = MakeSet("set-b", "setb", "Beta Set");
        const auto alpha = MakeCard("oracle-a", "Alpha Dragon", "printing-a", setA, "rare");
        const auto beta = MakeCard("oracle-b", "Beta Dragon", "printing-b", setA, "common");
        const auto gamma = MakeCard("oracle-c", "Gamma Angel", "printing-c", setB, "rare");
        storage.Store(MakeChunk({setA, setB}, {alpha, beta, gamma}), UpdateType::TotalReset);

        CardQuery all;
        const QueryPage firstPage = storage.QueryForCards(all, PageRequest{0, 2});
        Require(firstPage.TotalCards == 3 && firstPage.Cards.size() == 2,
                "first page should return two of three matching cards");
        Require(firstPage.HasMore(), "first page should report that another page exists");
        const QueryPage secondPage = storage.QueryForCards(all, PageRequest{2, 2});
        Require(secondPage.Cards.size() == 1 && !secondPage.HasMore(),
                "last page should return the remaining card and clear has_more");

        CardQuery filtered;
        filtered.NameParam("dragon");
        filtered.SetsParam({"SETA"});
        filtered.RarityParam(Rare);
        const QueryPage filteredPage = storage.QueryForCards(filtered);
        Require(filteredPage.TotalCards == 1 && filteredPage.Cards.size() == 1,
                "name, set, and rarity filters should intersect at Oracle-card level");
        Require(filteredPage.Cards.front().OracleId == "oracle-a",
                "filters should return the expected Oracle card");
        Require(filteredPage.Cards.front().Printings.size() == 1,
                "matching result should include the matching printing");

        CardQuery manaFilter;
        manaFilter.ManaCostParam({std::make_shared<magindex::types::MonoManaSymbol>(magindex::types::Red)});
        const QueryPage manaPage = storage.QueryForCards(manaFilter);
        Require(manaPage.TotalCards == 3,
                "public mana-symbol helpers should be usable in C++ query filters");

        auto invalidPatch = MakeChunk({setA}, {MakeCard("oracle-b", "Beta Dragon", "", setA)});
        bool rejectedInvalidPatch = false;
        try {
            storage.Store(invalidPatch, UpdateType::PatchSets);
        } catch (const std::runtime_error&) {
            rejectedInvalidPatch = true;
        }
        Require(rejectedInvalidPatch, "invalid patch should fail storage validation");

        CardQuery alphaQuery;
        alphaQuery.NameParam("Alpha Dragon");
        const QueryPage afterRollback = storage.QueryForCards(alphaQuery);
        Require(afterRollback.TotalCards == 1 && afterRollback.Cards.front().Printings.front().Id == "printing-a",
                "failed set patch should roll back its deletions and preserve the previous data");

        const auto replacement = MakeCard("oracle-b", "Beta Dragon", "printing-b-new", setA, "uncommon");
        storage.Store(MakeChunk({setA}, {replacement}), UpdateType::PatchSets);
        const QueryPage afterPatch = storage.QueryForCards(all);
        Require(afterPatch.TotalCards == 2,
                "successful set patch should remove cards that no longer have printings in the set");
        CardQuery betaQuery;
        betaQuery.NameParam("Beta Dragon");
        const QueryPage patchedBeta = storage.QueryForCards(betaQuery);
        Require(patchedBeta.TotalCards == 1 && patchedBeta.Cards.front().Printings.size() == 1,
                "patched card should have only the replacement set printing");
        Require(patchedBeta.Cards.front().Printings.front().Id == "printing-b-new",
                "set patch should replace the old printing with the new printing");

        const OracleSet setC = MakeSet("set-c", "setc", "Gamma Set");
        auto cardPatch = MakeChunk({setC}, {MakeCard("oracle-b", "Beta Dragon", "printing-c-new", setC)});
        cardPatch.SetIconSvgUris.emplace(setC.Id, "https://example.com/setc.svg");
        storage.Store(cardPatch, UpdateType::PatchCards);
        const auto patchedCard = storage.QueryForCards(betaQuery);
        Require(patchedCard.Cards.at(0).Printings.at(0).SetIconSvgUri == cardPatch.SetIconSvgUris.at(setC.Id),
                "a card patch should retain the icon for a newly tracked set");
    }

    void TestSetTypeDiscoveryAndFiltering() {
        TemporaryDirectory temporary;
        const auto databasePath = temporary.Path() / "cards.sqlite";
        const auto expansion = MakeSet("set-a", "seta");
        auto token = MakeSet("set-b", "setb");
        token.Type = "token";
        auto upcoming = MakeSet("set-c", "setc");
        upcoming.Type = "promo";
        upcoming.ReleasedAt = {};
        const auto secondExpansion = MakeSet("set-d", "setd");

        auto mixed = MakeCard("oracle-a", "Alpha Dragon", "printing-a", expansion, "common");
        mixed.Printings.front().PromoTypes = {"surgefoil", "promo", ""};
        mixed.Printings.front().FrameEffects = {"showcase", "extendedart"};
        mixed.Printings.push_back(MakeCard("oracle-a", "Alpha Dragon", "printing-b", token, "rare").Printings.front());
        mixed.Printings.back().PromoTypes = {"bundle", "surgefoil"};
        mixed.Printings.back().FrameEffects = {"showcase", "borderless"};
        const auto tokenOnly = MakeCard("oracle-b", "Beta Dragon", "printing-c", token);
        auto expansionOnly = MakeCard("oracle-c", "Aardvark Angel", "printing-d", expansion);
        expansionOnly.Faces.push_back(magindex::types::OracleFace{.Name = "Ancient Dragon"});
        expansionOnly.Printings.push_back(expansionOnly.Printings.front());
        expansionOnly.Printings.back().Id = "printing-e";
        {
            magindex::api::Context context(databasePath);
            Require(context.GetSetTypes().empty(), "an empty database should have no set types");
            context.StoreCards(MakeChunk({expansion, token}, {mixed, tokenOnly, expansionOnly}), UpdateType::TotalReset);
            magindex::storage::CardChunk catalog;
            catalog.SetCatalog = {expansion, token, upcoming, secondExpansion};
            context.StoreCards(catalog, UpdateType::None);
            std::map<std::string, OracleSet> sets;
            context.GetTrackedSets(sets);
            Require(sets.at(upcoming.Id).PrintingCount == 0 && !sets.at(upcoming.Id).ReleasedAt.ok(),
                    "set metadata without a release date or printings should be stored");
            Require(sets.at(token.Id).PrintingCount == 2, "catalog updates should preserve printings");
            Require(context.GetSetTypes() == std::vector<std::string>{"expansion", "promo", "token"},
                    "set type discovery should return sorted distinct values including catalog-only sets");

            magindex::types::CardQuery query;
            query.NameParam("dragon")->ExcludeSetTypesParam({"token", "promo"});
            const auto first = context.Query(query, {0, 1});
            const auto second = context.Query(query, {1, 1});
            const auto pastEnd = context.Query(query, {2, 1});
            Require(first.TotalCards == 2 && first.HasMore() && first.Cards.at(0).OracleId == "oracle-a" &&
                        first.Cards.at(0).Printings.size() == 1 &&
                        first.Cards.at(0).Printings.at(0).Id == "printing-a",
                    "the first page should count distinct visible cards and omit excluded printings");
            Require(second.TotalCards == 2 && !second.HasMore() && second.Cards.at(0).OracleId == "oracle-c" &&
                        second.Cards.at(0).Printings.size() == 2,
                    "a later face-name match should appear once with all of its visible printings");
            Require(pastEnd.TotalCards == 2 && pastEnd.Cards.empty() && !pastEnd.HasMore(),
                    "an offset past the last match should still report the full count");

            query.NameParam("alpha")->SetsParam({"SETA", token.Code})->RarityParam(magindex::types::Rare);
            Require(context.Query(query).TotalCards == 0,
                    "set, set type, and rarity filters should match the same printing");
            query.ExcludeSetTypesParam({});
            Require(context.Query(query).Cards.at(0).Printings.at(0).Id == "printing-b",
                    "clearing the exclusion should reveal the previously hidden printing");
        }

        MagindexHandle* rawHandle = nullptr;
        Require(magindex_open(temporary.Path().string().c_str(), databasePath.string().c_str(), &rawHandle) ==
                    MAGINDEX_STATUS_OK, "C API should open the set-type fixture");
        std::unique_ptr<MagindexHandle, decltype(&magindex_close)> handle(rawHandle, &magindex_close);
        char* rawResult = nullptr;
        std::size_t size = 0;
        Require(magindex_get_set_types_json(handle.get(), &rawResult, &size) == MAGINDEX_STATUS_OK,
                "C API should return set types");
        std::unique_ptr<char, decltype(&magindex_free_string)> setTypes(rawResult, &magindex_free_string);
        Require(setTypes.get()[size] == '\0' &&
                    json::parse(std::string(setTypes.get(), size)) == json::array({"expansion", "promo", "token"}),
                "C API should return a NUL-terminated JSON array of set types");
        Require(magindex_get_treatment_tags_json(handle.get(), &rawResult, &size) == MAGINDEX_STATUS_OK,
                "C API should return treatment tags");
        std::unique_ptr<char, decltype(&magindex_free_string)> tags(rawResult, &magindex_free_string);
        Require(tags.get()[size] == '\0' && json::parse(std::string(tags.get(), size)) ==
                    json{{"promo_types", json::array({"bundle", "promo", "surgefoil"})},
                         {"frame_effects", json::array({"borderless", "extendedart", "showcase"})}},
                "C API should return sorted distinct tags across all stored printings");
        Require(magindex_query_json(handle.get(), R"({"name":"alpha","sets":["SETA","setb"],"exclude_set_types":["token"]})",
                                    &rawResult, &size) == MAGINDEX_STATUS_OK,
                "C API queries should accept set codes alongside set type exclusions");
        std::unique_ptr<char, decltype(&magindex_free_string)> result(rawResult, &magindex_free_string);
        const auto page = json::parse(std::string(result.get(), size));
        Require(page.at("total_cards") == 1 && page.at("cards").at(0).at("printings").size() == 1 &&
                    page.at("cards").at(0).at("printings").at(0).at("set_type") == "expansion",
                "C API results should omit excluded printings");
        Require(magindex_query_json(handle.get(), R"({"sets":["set-a"]})", &rawResult, &size) == MAGINDEX_STATUS_OK,
                "C API should accept a string that matches no set code");
        result.reset(rawResult);
        const auto unmatchedSet = json::parse(std::string(result.get(), size));
        Require(unmatchedSet.at("total_cards") == 0 && unmatchedSet.at("cards").empty(),
                "set IDs should not match the set code filter");
        Require(magindex_query_json(handle.get(), R"({"exclude_set_types":[123]})", &rawResult, &size) ==
                    MAGINDEX_STATUS_INVALID_ARGUMENT && rawResult == nullptr && size == 0,
                "C API should reject non-string set types and reset output arguments");
        Require(magindex_clear(handle.get()) == MAGINDEX_STATUS_OK, "C API should clear the fixture");
        Require(magindex_get_set_types_json(handle.get(), &rawResult, &size) == MAGINDEX_STATUS_OK,
                "C API should return a result for an empty set catalog");
        setTypes.reset(rawResult);
        Require(json::parse(std::string(setTypes.get(), size)) == json::array(),
                "C API should return an empty JSON array after clearing the catalog");
        Require(magindex_get_treatment_tags_json(handle.get(), &rawResult, &size) == MAGINDEX_STATUS_OK,
                "C API should return treatment tags for an empty catalog");
        tags.reset(rawResult);
        Require(json::parse(std::string(tags.get(), size)) ==
                    json{{"promo_types", json::array()}, {"frame_effects", json::array()}},
                "C API should return two empty treatment groups after clearing the catalog");
    }

    void TestCApiQueryAndErrorBuffer() {
        TemporaryDirectory temporary;
        const std::string environmentPath = temporary.Path().string();
        const std::string databasePath = (temporary.Path() / "cards.sqlite").string();

        MagindexHandle* rawHandle = nullptr;
        const MagindexStatus openStatus = magindex_open(environmentPath.c_str(), databasePath.c_str(), &rawHandle);
        Require(openStatus == MAGINDEX_STATUS_OK && rawHandle != nullptr,
                "C API should open an empty local database");
        std::unique_ptr<MagindexHandle, decltype(&magindex_close)> handle(rawHandle, &magindex_close);

        char* rawResult = nullptr;
        std::size_t resultSize = 0;
        const MagindexStatus queryStatus = magindex_query_json(handle.get(), "{}", &rawResult, &resultSize);
        Require(queryStatus == MAGINDEX_STATUS_OK && rawResult != nullptr,
                "C API should accept an empty query object");
        const json result = json::parse(std::string(rawResult, resultSize));
        magindex_free_string(rawResult);
        Require(result.at("total_cards") == 0 && result.at("cards").empty(),
                "empty database query should return an empty page");

        rawResult = nullptr;
        resultSize = 0;
        const MagindexStatus emptyColorsStatus = magindex_query_json(
            handle.get(), R"({"colors":{"op":"exactly","colors":[]}})", &rawResult, &resultSize);
        Require(emptyColorsStatus == MAGINDEX_STATUS_OK,
                "empty color list should be accepted by the C API query parser");
        magindex_free_string(rawResult);

        rawResult = nullptr;
        resultSize = 0;
        const MagindexStatus invalidQueryStatus =
            magindex_query_json(handle.get(), "{", &rawResult, &resultSize);
        Require(invalidQueryStatus == MAGINDEX_STATUS_QUERY_ERROR,
                "malformed query JSON should return QUERY_ERROR");

        std::size_t requiredSize = 0;
        Require(magindex_get_last_error(handle.get(), nullptr, 0, &requiredSize) == MAGINDEX_STATUS_OK &&
                    requiredSize > 1,
                "error buffer size query should report a non-empty message");
        std::vector<char> errorBuffer(requiredSize);
        Require(magindex_get_last_error(handle.get(), errorBuffer.data(), errorBuffer.size(), &requiredSize) ==
                    MAGINDEX_STATUS_OK,
                "C API should copy the last error into a caller buffer");
        Require(std::string(errorBuffer.data()).size() + 1 == requiredSize,
                "reported error size should include the terminating NUL");
    }

    void TestSetIconMigrationAndBackfill() {
        using magindex::storage::CardChunk;
        using magindex::storage::SQLiteStorage;

        TemporaryDirectory temporary;
        const auto databasePath = temporary.Path() / "cards.sqlite";
        const auto set = MakeSet("set-a", "seta");
        const auto card = MakeCard("oracle-a", "Alpha Dragon", "printing-a", set);
        {
            SQLiteStorage storage(databasePath);
            storage.Store(MakeChunk({set}, {card}), UpdateType::TotalReset);
        }
        {
            SQLite::Database database(databasePath.string(), SQLite::OPEN_READWRITE);
            database.exec("ALTER TABLE sets DROP COLUMN icon_svg_uri");
            database.exec("PRAGMA user_version = 1");
        }

        const std::string setIcon = "https://example.com/sets/seta.svg?version=2";
        {
            SQLiteStorage storage(databasePath);
            std::map<std::string, OracleSet> trackedSets;
            storage.GetAllTrackedSets(trackedSets);
            Require(trackedSets.at(set.Id).IconSvgUri.empty() && trackedSets.at(set.Id).PrintingCount == 1,
                    "schema migration should preserve the set and its existing printing");

            CardChunk icons;
            icons.SetIconSvgUris = {{set.Id, setIcon}, {"untracked", setIcon}};
            storage.Store(icons, UpdateType::None);
            storage.GetAllTrackedSets(trackedSets);
            Require(trackedSets.size() == 1 && trackedSets.at(set.Id).IconSvgUri == setIcon,
                    "a metadata-only update should backfill the icon of the tracked set");

            storage.Store(MakeChunk({set}, {card}), UpdateType::PatchSets);
            const auto page = storage.QueryForCards(magindex::types::CardQuery{});
            Require(page.Cards.at(0).Printings.at(0).SetIconSvgUri == setIcon,
                    "a set patch without an icon should preserve the stored URI");
        }

        MagindexHandle* rawHandle = nullptr;
        Require(magindex_open(temporary.Path().string().c_str(), databasePath.string().c_str(), &rawHandle) ==
                    MAGINDEX_STATUS_OK,
                "C API should reopen the migrated database");
        std::unique_ptr<MagindexHandle, decltype(&magindex_close)> handle(rawHandle, &magindex_close);

        char* rawResult = nullptr;
        std::size_t size = 0;
        Require(magindex_get_tracked_sets_json(handle.get(), &rawResult, &size) == MAGINDEX_STATUS_OK,
                "C API should return tracked sets");
        std::unique_ptr<char, decltype(&magindex_free_string)> trackedResult(rawResult, &magindex_free_string);
        const auto trackedJson = json::parse(std::string(trackedResult.get(), size));
        Require(trackedJson.at(set.Id).at("icon_svg_uri") == setIcon,
                "tracked-set JSON should include the original icon URI");

        Require(magindex_query_json(handle.get(), "{}", &rawResult, &size) == MAGINDEX_STATUS_OK,
                "C API should return cards from the migrated database");
        std::unique_ptr<char, decltype(&magindex_free_string)> queryResult(rawResult, &magindex_free_string);
        const auto queryJson = json::parse(std::string(queryResult.get(), size));
        Require(queryJson.at("cards").at(0).at("printings").at(0).at("set_icon_svg_uri") == setIcon,
                "printing JSON should include the set icon URI");
    }

    void RunTest(std::string_view name, const std::function<void()>& test, int& failures) {
        try {
            test();
            std::cout << "[PASS] " << name << '\n';
        } catch (const std::exception& error) {
            ++failures;
            std::cerr << "[FAIL] " << name << ": " << error.what() << '\n';
        }
    }
}

int main() {
    int failures = 0;
    RunTest("processor reads and filters gzip JSONL", TestProcessorReadsAndFiltersJsonl, failures);
    RunTest("processor reports malformed JSONL line", TestProcessorReportsMalformedLine, failures);
    RunTest("storage filters, paginates, and rolls back failed patch", TestStorageQueryPaginationAndPatchRollback,
            failures);
    RunTest("C API query and error buffer", TestCApiQueryAndErrorBuffer, failures);
    RunTest("set type discovery and query filtering", TestSetTypeDiscoveryAndFiltering, failures);
    RunTest("set icon migration and backfill", TestSetIconMigrationAndBackfill, failures);
    return failures == 0 ? 0 : 1;
}
