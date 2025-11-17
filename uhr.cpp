#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <map>
#include <iomanip>
#include <iostream>
#include <unistd.h>


std::string hours[] = {"Ein", "Zwei", "Drei", "Vier", "Fuenf", "Sechs", "Sieben", "Acht", "Neun", "Zehn"
"Elf", "Zwoelf"}; 

uint8_t approxMins[] = {15, 20, 30, 45};
std::string pre[][2] = {{"viertel", "nach"}, {"zwanzig", "nach"}, {"halb"}, {"viertel", "vor"}}; 


tm* getTime() {
    time_t rawtime; 
    time(&rawtime);
    struct tm* _time = localtime(&rawtime);
    return _time;
}

uint8_t approxMin(int minute) {
    uint8_t _min = 60; 
    uint8_t out = 0;
    for (int i = 0; i < 4; i++) {
        uint8_t diff = abs(approxMins[i] - minute);
        if (diff < _min) 
        {
            _min = diff;
            out = approxMins[i];
        }
    }
    return out;
}


int main() {
    using namespace std;
    while (1) {
        struct tm* currTime = getTime();
        uint8_t appMin = approxMin(currTime->tm_min);
        int hour = currTime->tm_hour % 12;
        string preOut = "";
        switch (appMin)
        {
        case 15:
            preOut = "viertel nach";
            break;
        case 20:
            preOut = "zwanzig nach";
            break;
        case 30:
            preOut = "halb";
            break;
        case 45:
            preOut = "viertel vor";
            break;
        default:
            break;
        }
        cout << "Es ist " << preOut << " " << hours[hour] << endl;
        sleep(1);
    }
    return 0;
} 