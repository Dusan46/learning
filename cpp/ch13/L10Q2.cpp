#include <iostream>

struct Fraction
{
    int numerator {};
    int denominator {1};
};

Fraction getFraction()
{
    Fraction fraction {};
    std::cout << "Enter a value for the numerator: ";
    std::cin >> fraction.numerator;

    std::cout << "Enter a value for the denominator: ";
    std::cin >> fraction.denominator;

    return fraction;
}

Fraction multiplyFraction(const Fraction& frac1, const Fraction& frac2)
{
    return {frac1.numerator*frac2.numerator, frac1.denominator*frac2.denominator};
}

void printFraction(const Fraction& fraction)
{

    std::cout << fraction.numerator << "/" << fraction.denominator;
}

int main() {
    Fraction frac1{getFraction()};

    std::cout << '\n';

    Fraction frac2{getFraction()};

    std::cout << '\n';

    std::cout << "Your fractions multiplied together: ";
     printFraction(multiplyFraction(frac1, frac2));
   
    std::cout << '\n';

    return 0;
}