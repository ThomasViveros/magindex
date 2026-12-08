#pragma once

/** \file query_builder.h \brief C++ query filters and operators. */
#include <cstdint>
#include <memory>
#include <map>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "color.h"
#include "rarity.h"

namespace magindex::types {

/** \brief Comparison operators accepted by numeric card filters. */
enum EqualityOperators : uint8_t {
    GreaterThan, ///< Strictly greater than.
    GreaterThanOrEqualTo, ///< Greater than or equal to.
    LessThan, ///< Strictly less than.
    LessThanOrEqualTo, ///< Less than or equal to.
    EqualTo, ///< Equal to.
};

/** \brief Boolean connector used between cumulative numeric clauses. */
enum LogicalOperators : uint8_t {
    And, ///< Require both connected clauses.
    Or ///< Require either connected clause.
};

/** \brief Set/color-mask comparison modes. */
enum ColorOperators : uint8_t {
    Exactly, ///< Match the requested color mask exactly.
    AtMost, ///< Match cards whose colors are a subset of the requested mask.
    Including, ///< Match cards whose colors contain every requested bit.
};

/** \brief Legality values accepted by C++ legality filters. */
enum LegalityOperators : uint8_t {
    Legal, ///< Scryfall status `legal`.
    Banned, ///< Scryfall status `banned`.
    NotLegal, ///< Scryfall status `not_legal`.
};

/** \brief Numeric comparison, integer operand, and connector used with this clause. */
using NumericalQuery = std::tuple<EqualityOperators, int32_t, LogicalOperators>;

/**
 * \brief Fluent query description for Oracle cards and their printings.
 *
 * Repeated numeric filters and rarity filters accumulate. Name, set, set type, color,
 * legality, type, and mana-symbol setters replace the corresponding filter.
 * Setter methods return this query's address to support pointer-based chaining.
 *
 * The C JSON query API exposes most of these filters; its accepted JSON shape
 * is documented on the project main page.
 */
class CardQuery {
public:

    /**
     * \brief Match card or face names containing \p InName.
     * \param InName ASCII-case-insensitive substring.
     * \return This query.
     */
    CardQuery *NameParam(std::string InName) {
        _name = std::move(InName);
        return this;
    }


    /**
     * \brief Restrict results to printings from the supplied sets.
     * \param InSets Scryfall set codes, matched case-insensitively.
     * \return This query.
     */
    CardQuery *SetsParam(std::vector<std::string> InSets) {
        _sets = std::move(InSets);
        return this;
    }

    /** \brief Exclude printings whose set type exactly matches any supplied value. */
    CardQuery *ExcludeSetTypesParam(std::vector<std::string> setTypes) {
        _excludedSetTypes = std::move(setTypes);
        return this;
    }

    /** \brief Add a power comparison. \param PowerEquality Comparison operator. \param InPower Integer operand. \param PowerLogic Connector for this clause. \return This query. */
    CardQuery *PowerParam(EqualityOperators PowerEquality, int32_t InPower, LogicalOperators PowerLogic = LogicalOperators::And) {
        _power.emplace_back(PowerEquality, InPower, PowerLogic);
        return this;
    }
    /** \brief Add a toughness comparison. \param ToughnessEquality Comparison operator. \param InToughness Integer operand. \param ToughnessLogic Connector for this clause. \return This query. */
    CardQuery *ToughnessParam(EqualityOperators ToughnessEquality, int32_t InToughness, LogicalOperators ToughnessLogic = LogicalOperators::And) {
        _toughness.emplace_back(ToughnessEquality, InToughness, ToughnessLogic);
        return this;
    }
    /** \brief Add a loyalty comparison. \param LoyaltyEquality Comparison operator. \param InLoyalty Integer operand. \param LoyaltyLogic Connector for this clause. \return This query. */
    CardQuery *LoyaltyParam(EqualityOperators LoyaltyEquality, int32_t InLoyalty, LogicalOperators LoyaltyLogic = LogicalOperators::And) {
        _loyalty.emplace_back(LoyaltyEquality, InLoyalty, LoyaltyLogic);
        return this;
    }
    /** \brief Add a defense comparison. \param DefenseEquality Comparison operator. \param InDefense Integer operand. \param DefenseLogic Connector for this clause. \return This query. */
    CardQuery *DefenseParam(EqualityOperators DefenseEquality, int32_t InDefense, LogicalOperators DefenseLogic = LogicalOperators::And) {
        _defense.emplace_back(DefenseEquality, InDefense, DefenseLogic);
        return this;
    }

    /**
     * \brief Filter by card colors or color identity.
     * \param ColorOperator Exact, subset, or inclusion comparison.
     * \param InColors Requested color bitmask; zero is rejected.
     * \param bIsColorIdentity If true, compare color identity rather than colors.
     * \return This query.
     */
    CardQuery *ColorsParam(ColorOperators ColorOperator, Colors InColors, bool bIsColorIdentity = false) {
        if (InColors == Color::NA) {
            throw std::invalid_argument("Invalid color operator");
        }
        _colors = {ColorOperator, InColors};
        _hasColors = true;
        _isColorIdentity = bIsColorIdentity;
        return this;
    }

    /**
     * \brief Require the specified legality status in each format.
     * \param InLegalities Format name to expected legality mapping.
     * \return This query.
     */
    CardQuery *LegalitiesParam( std::map<std::string, LegalityOperators> InLegalities) {
        _legalities = std::move(InLegalities);
        return this;
    }

    /**
     * \brief Require every listed supertype on the card or one of its faces.
     * \param InSupertypes Supertypes to match.
     * \return This query.
     */
    CardQuery *SupertypesParam(std::vector<std::string> InSupertypes) {
        _supertypes = std::move(InSupertypes);
        return this;
    }

    /**
     * \brief Require every listed subtype on the card or one of its faces.
     * \param InSubtypes Subtypes to match.
     * \return This query.
     */
    CardQuery *SubtypesParam(std::vector<std::string> InSubtypes) {
        _subtypes = std::move(InSubtypes);
        return this;
    }

    /**
     * \brief Require each mana-symbol token to occur in the card or a face cost.
     * \param InManaSymbols Symbol implementations that provide Scryfall-formatted tokens.
     * \return This query.
     */
    CardQuery *ManaCostParam(std::vector<std::shared_ptr<ManaSymbol>> InManaSymbols) {
        _manaSymbols = std::move(InManaSymbols);
        return this;
    }

    /**
     * \brief Add a printing rarity filter.
     * \param InRarity Rarity to include.
     * \return This query.
     */
    CardQuery* RarityParam(Rarity InRarity) {
        _rarity.push_back(InRarity);
        return this;
    }
    /**
     * \brief Add a converted-mana-cost / mana-value comparison.
     * \param EqualityOperator Comparison operator.
     * \param InCMC Integer operand.
     * \param CMCLogic Connector for this clause.
     * \return This query.
     */
    CardQuery* CMCParam(EqualityOperators EqualityOperator, int32_t InCMC, LogicalOperators CMCLogic = LogicalOperators::And) {
        _cmc.emplace_back(EqualityOperator, InCMC, CMCLogic);
        return this;
    }

    [[nodiscard]] const std::string &Name() const noexcept { return _name; }
    [[nodiscard]] const std::vector<std::string> &Sets() const noexcept { return _sets; }
    [[nodiscard]] const std::vector<std::string> &ExcludedSetTypes() const noexcept { return _excludedSetTypes; }
    [[nodiscard]] const std::vector<NumericalQuery> &Power() const noexcept { return _power; }
    [[nodiscard]] const std::vector<NumericalQuery> &Toughness() const noexcept { return _toughness; }
    [[nodiscard]] const std::vector<NumericalQuery> &Loyalty() const noexcept { return _loyalty; }
    [[nodiscard]] const std::vector<NumericalQuery> &Defense() const noexcept { return _defense; }
    [[nodiscard]] bool HasColors() const noexcept { return _hasColors; }
    [[nodiscard]] bool IsColorIdentity() const noexcept { return _isColorIdentity; }
    [[nodiscard]] const auto &ColorsFilter() const noexcept { return _colors; }
    [[nodiscard]] const std::map<std::string, LegalityOperators> &Legalities() const noexcept { return _legalities; }
    [[nodiscard]] const std::vector<std::string> &Supertypes() const noexcept { return _supertypes; }
    [[nodiscard]] const std::vector<std::string> &Subtypes() const noexcept { return _subtypes; }
    [[nodiscard]] const std::vector<std::shared_ptr<ManaSymbol>> &ManaSymbols() const noexcept { return _manaSymbols; }
    [[nodiscard]] const std::vector<Rarity> &Rarities() const noexcept { return _rarity; }
    [[nodiscard]] const std::vector<NumericalQuery> &CMC() const noexcept { return _cmc; }

private:

    std::string _name;
    std::vector<std::string> _sets;
    std::vector<std::string> _excludedSetTypes;
    std::vector<NumericalQuery> _power;
    std::vector<NumericalQuery> _toughness;
    std::vector<NumericalQuery> _loyalty;
    std::vector<NumericalQuery> _defense;
    std::tuple<ColorOperators, Colors> _colors;
    bool _hasColors = false;
    //If the colors should represent the identity.
    bool _isColorIdentity = false;
    std::map<std::string, LegalityOperators> _legalities;
    std::vector<std::string> _supertypes;
    std::vector<std::string> _subtypes;
    std::vector<std::shared_ptr<ManaSymbol>> _manaSymbols;
    std::vector<Rarity> _rarity;
    std::vector<NumericalQuery> _cmc;
};
}
