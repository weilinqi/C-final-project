//
// Created by 张梓玥 on 2026/11/13.
#include<iostream>
#include<string>
using namespace std;
int main()
{
    string s;
    while (s!="/0");
    {
        cin>>s;
        for (int i=0;i<=s.size();i++)
        {
            if ((char(s[i])>='65') or (char(s[i])<='90'))
            {
                s[i]=char(char(s[i])+32);
            }
            else if ((char(s[i])>='97') or (char(s[i])<='112'))
            {
                s[i]=char(char(s[i])-32);
            }
            else
            {
                string s2[i]=s[i];
            }
        }


    }




}