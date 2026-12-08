#pragma once

/** \file color.h \brief Color masks and mana-symbol query helpers. */
#include <cstdint>
#include <format>
#include <stdexcept>
#include <map>
#include <string>


namespace magindex::types {

/** \brief Unsigned bitmask used to combine color flags. */
using Colors = std::uint8_t;

/** \brief Individual color flags used by query and card models. */
enum Color : uint8_t {
    NA = 0, ///< Empty color mask.
    Colorless = 1 << 0, ///< Colorless marker.
    White = 1 << 1, ///< White mana.
    Blue = 1 << 2, ///< Blue mana.
    Black = 1 << 3, ///< Black mana.
    Red = 1 << 4, ///< Red mana.
    Green = 1 << 5 ///< Green mana.
};

/**
 * \brief Convert a one-letter Scryfall color code to a color flag.
 * \param c One of `C`, `W`, `U`, `B`, `R`, or `G`.
 * \return The corresponding \ref Color value.
 * \throws std::invalid_argument If \p c is not a supported color code.
 */
constexpr Color CharToColor(char c) {
    switch (c) {
        case 'C' : return Colorless;
        case 'W' : return White;
        case 'U' : return Blue;
        case 'B' : return Black;
        case 'R' : return Red;
        case 'G' : return Green;
        default: break;
    }
    throw std::invalid_argument("No mana color code exists for this color value");
};

/**
 * \brief Convert one color flag to its Scryfall color code.
 * \param color A single \ref Color value.
 * \return One of `C`, `W`, `U`, `B`, `R`, or `G`.
 * \throws std::invalid_argument If the value is not a single color flag.
 */
constexpr char ManaColorCode(Color color) {
    switch (color) {
        case Color::Colorless: return 'C';
        case Color::White: return 'W';
        case Color::Blue: return 'U';
        case Color::Black: return 'B';
        case Color::Red: return 'R';
        case Color::Green: return 'G';
        case Color::NA: break;
    }
    throw std::invalid_argument("No mana color code exists for this color value");
}

/**
 * \brief Interface for an object that formats one mana-symbol token.
 *
 * `CardQuery::ManaCostParam` accepts shared pointers to this interface.
 */
class ManaSymbol {
public:
    virtual ~ManaSymbol() = default;

    /**
     * \brief Return the symbol in Scryfall notation, including braces.
     * \return One formatted symbol token.
     */
    virtual std::string GetManaSymbolString() = 0;
};

/** \brief One colored or colorless mana symbol such as `{W}` or `{C}`. */
class MonoManaSymbol : public ManaSymbol {
public:
    MonoManaSymbol() = delete;

    /** \brief Construct a symbol for \p InColor. */
    explicit MonoManaSymbol(Color InColor) : _color(InColor) {
    };

    std::string GetManaSymbolString() override {
        return std::format("{{{}}}", ManaColorCode(_color));
    }

private:
    Color _color;
};

/** \brief A two-color hybrid symbol such as `{W/U}`. */
class DualManaSymbol : public ManaSymbol {
public:
    DualManaSymbol() = delete;

    /**
     * \brief Construct a hybrid symbol from two distinct colors.
     * \throws std::logic_error If both input colors are equal.
     */
    explicit DualManaSymbol(Color InColorOne, Color InColorTwo) {
        if (InColorOne == InColorTwo) {
            throw std::logic_error("DualManaSymbol cannot be used with the same color");
        }
        if (InColorOne < InColorTwo) {
            PrimaryColor = InColorOne;
            SecondaryColor = InColorTwo;
        } else {
            PrimaryColor = InColorTwo;
            SecondaryColor = InColorOne;
        }
    }

    std::string GetManaSymbolString() override {
        return std::format("{{{}/{}}}", ManaColorCode(PrimaryColor), ManaColorCode(SecondaryColor));
    }

private:
    Color PrimaryColor, SecondaryColor;
};

/** \brief A two-generic-or-one-color hybrid symbol such as `{2/R}`. */
class DiscountManaSymbol : public ManaSymbol {
public:
    DiscountManaSymbol() = delete;

    /**
     * \brief Construct a discount symbol for a colored mana type.
     * \throws std::logic_error If \p InColor is colorless.
     */
    explicit DiscountManaSymbol(Color InColor) {
        if (InColor == Color::Colorless) {
            throw std::logic_error("DiscountManaSymbol cannot be colorless");
        }
        Color = InColor;
    }

    std::string GetManaSymbolString() override {
        return std::format("{{2/{}}}", ManaColorCode(Color));
    }

private:
    Color Color;
};

/** \brief A colored phyrexian symbol such as `{W/P}`. */
class MonoPainManaSymbol : public ManaSymbol {
public:
    MonoPainManaSymbol() = delete;

    /**
     * \brief Construct a phyrexian symbol for a colored mana type.
     * \throws std::logic_error If \p InColor is colorless.
     */
    explicit MonoPainManaSymbol(Color InColor) {
        if (InColor == Color::Colorless) {
            throw std::logic_error("MonoPainManaSymbol cannot be colorless");
        }
        Color = InColor;
    }

    std::string GetManaSymbolString() override {
        return std::format("{{{}/P}}", ManaColorCode(Color));
    }

private:
    Color Color;
};

/** \brief A two-color phyrexian hybrid symbol such as `{W/U/P}`. */
class DualPainManaSymbol : public ManaSymbol {
public:
    DualPainManaSymbol() = delete;

    /**
     * \brief Construct a phyrexian hybrid symbol from two distinct colors.
     * \throws std::logic_error If either color is colorless or the colors are equal.
     */
    explicit DualPainManaSymbol(Color InColorOne, Color InColorTwo) {
        if (InColorOne == Color::Colorless || InColorTwo == Color::Colorless) {
            throw std::logic_error("DualPainManaSymbol cannot have colorless");
        }
        if (InColorOne == InColorTwo) {
            throw std::logic_error("DualPainManaSymbol cannot have two of the same color");
        }

        if (InColorOne < InColorTwo) {
            PrimaryColor = InColorOne;
            SecondaryColor = InColorTwo;
        } else {
            PrimaryColor = InColorTwo;
            SecondaryColor = InColorOne;
        }
    }

    std::string GetManaSymbolString() override {
        return std::format("{{{}/{}/P}}", ManaColorCode(PrimaryColor), ManaColorCode(SecondaryColor));
    }

private:
    Color PrimaryColor, SecondaryColor;
};

/** \brief Snow mana symbol `{S}`. */
class SnowManaSymbol : public ManaSymbol {
public:
    /** \brief Return the snow symbol in Scryfall notation. */
    std::string GetManaSymbolString() override {
        return std::string{"{S}"};
    }
};

}
