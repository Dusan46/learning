#include <iostream>
#include <string>
#include <string_view> 

struct Monster
{
    enum MonsterType
    {
        ogre, 
        dragon, 
        orc,
        giant_spider,
        slime,
    };

    MonsterType type {};
    std::string name {};
    double health {100}; // start with full health
};

constexpr std::string_view getMonsterType(Monster::MonsterType mt)
{
    using enum Monster::MonsterType;
    switch (mt)
    {
    case ogre: return "Ogre";
    case dragon:   return "Dragon";
    case orc:  return "Orc";
    case giant_spider: return "Giant spider";
    case slime:   return "Slime";
    default:    return "???";
    }
}

std::ostream& operator<<(std::ostream& out, Monster::MonsterType& mt)
{
    out << getMonsterType(mt);
    return out;
}

void printMonster(Monster& monster)
{
    std::cout << "This " << monster.type << " is named " << monster.name <<
    " and has " << monster.health << " health.\n";
}

int main()
{
    Monster m1 {Monster::ogre,"Torg", 143};
    Monster m2 {Monster::slime, "Burp", 23};

    printMonster(m1);
    printMonster(m2);

    return 0;
}