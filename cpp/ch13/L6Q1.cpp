#include <iostream>
#include <string_view>

enum class Animal
{
    pig,
    chicken,
    goat,
    cat,
    dog,
    duck,
};

constexpr std::string_view getAnimalName(Animal animal)
{
    using enum Animal;

    switch (animal)
    {
        case pig:       return "pig";
        case chicken:   return "chicken";
        case goat:      return "goat";
        case cat:       return "cat";
        case dog:       return "dog";
        case duck:      return "duck";
        default:        return "unknown";
    }
}

constexpr int printNumberOfLegs(Animal animal)
{
    using enum Animal;

    switch (animal)
    {
        case pig:       return 4;
        case chicken:   return 2;
        case goat:      return 4;
        case cat:       return 4;
        case dog:       return 4;
        case duck:      return 2;
        default:        return 0;
    }
}

int main() {

    constexpr Animal c {Animal::cat};
    std::cout << "A " << getAnimalName(c) << " has " << printNumberOfLegs(c) << " legs\n";

    constexpr Animal ch {Animal::chicken};
    std::cout << "A " << getAnimalName(ch) << " has " << printNumberOfLegs(ch) << " legs\n";
    return 0;
}