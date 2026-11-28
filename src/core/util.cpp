#include<iostream>
#include "util.h"
#include <cstdlib>
using namespace std;


// Primitive helper utilities, clamping, and screen control

int clampInt(int val, int minVal, int maxVal)
{
    if(val<minVal)
    {
        return minVal;
    }
    else if(val>maxVal)
    {
        return maxVal;
    }
    else
    {
        return val;
    }
}

// removing white spaces

void trimWhitespace(char* str)
{
    if(str==nullptr)
    {
        return;
    }

    int start=0;
    int end=0;
    int i=0;

    // Skip leading whitespace
    while(str[start]==' ' || str[start]=='\t' ||
          str[start]=='\n' || str[start]=='\r' ||
          str[start]=='\v' || str[start]=='\f')
          {
               start++;
          }

    // Find the end of the string
    while(str[end]!='\0')
    {
        end++;
    }
    end--;

    // Skip trailing whitespace
    while(end>=start &&
          (str[end]==' ' || str[end]=='\t' ||
           str[end]=='\n' || str[end]=='\r' ||
           str[end]=='\v' || str[end]=='\f'))
           {
                end--;
          }

    // Shift characters to the beginning
    while(start<=end)
    {
        str[i]=str[start];
        i++;
        start++;
    }

    // Terminate the string
    str[i]='\0';
}

// Equal strings

bool stringEquals(const char* a, const char* b)
{
    if(a==nullptr || b==nullptr)
    {
        return false;
    }

    int i=0;

    while(a[i]!='\0' && b[i]!='\0')
    {
        if(a[i]!=b[i])
        {
            return false;
        }
        i++;
    }

    if(a[i]=='\0' && b[i]=='\0')
    {
        return true;
    }
    else
    {
        return false;
    }
}


// Printing headings

void printHeader(const char* title)
{
    if(title==nullptr)
    {
        return;
    }

    for(int i=0;i<40;i++)
    {
        cout<<"=";
    }
    cout<<endl;

    cout<<title<<endl;

    for(int i=0;i<40;i++)
    {
        cout<<"=";
    }
    cout<<endl;
}

// clearing screen

void clearScreen()
{
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}