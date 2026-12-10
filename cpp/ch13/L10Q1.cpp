#include <iostream>

struct AddStat
{
    int ads_watched {};
    double percentage_clicked {};
    double avg_earn {};
};

AddStat getStat()
{
    AddStat current_day {};
    std::cout << "Enter number of adds watched today: ";
    std::cin >> current_day.ads_watched;

    std::cout << "Enter percentage of adds clicked today: ";
    std::cin >> current_day.percentage_clicked;

    std::cout << "The average earnings per clicked ad: ";
    std::cin >> current_day.avg_earn;

    return current_day;
}


void printRevenue(const AddStat& website)
{

    std::cout << "Number of adds watched today: " << website.ads_watched << '\n';
    std::cout << "Percentage of adds clicked today: " << 100*website.percentage_clicked << "% \n";
    std::cout << "The average earnings per clicked ad: " << website.avg_earn << '\n';

    std::cout << "Today revenue: " << website.ads_watched * website.percentage_clicked * website.avg_earn << '\n';
}

int main() {
    AddStat current_day{getStat()};
    printRevenue(current_day);
   
    return 0;
}