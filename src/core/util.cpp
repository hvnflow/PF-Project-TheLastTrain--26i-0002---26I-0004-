#include "util.h"
#include <iostream>
#include <cstdlib>
// Primitive helper utilities, clamping, and screen control
using namespace std;
int clampInt(int val, int minVal, int maxVal)
{
    if(val>maxVal)
        return maxVal;
    else if (val<minVal)
        return minVal;
    return val;
}



bool stringEquals(const char* a, const char* b)
{
    int i=0;
    while(a[i]!='\0'&& b[i] !='\0')
    {    
    
        if(a[i]!=b[i])
            return false;
        i++;
    }
    //check if both strings ended at the same length
    return a[i]==b[i];
}

void printHeader(const char* title)
{
    cout << "====================================" << endl;
    cout << "          " << title << endl;
    cout << "====================================" << endl;
}
void clearScreen()
{
    system("clear || cls");
}
