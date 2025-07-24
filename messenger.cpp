#include <ncurses.h>
#include <iostream>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
using namespace std;


void login(){
    string user;
    char *password;
    char *confpass;
    cout<<"Enter your username: ";cin>>user;
    password = getpass("Enter the password: ");
    cout<<"\x1B[36mTexting\033[0m"<<endl;
}

void signup(){

}


int main()
{
    char option;
// Main Phantom Messenger Logo
    cout <<"\x1B[36m                                           |"                                         << endl;
    cout <<"...::::::::::::::::::::::::::::::...       |"                                         << endl;
    cout <<"..:::::;********************::::::..       |        Welcome to Phantom Messenger "    << endl;
    cout <<".::::::**********************::::::.       |        Version 0.0.1"                    << endl;
    cout <<".::::::*******PHANTOM********::::::.       |"                                         << endl;
    cout <<".::::::******MESSENGER*******::::::.       |        https://github.com/---"           << endl;
    cout <<".::::::**********************::::::.       |"                                         << endl;
    cout <<".:::::::********************:::::::.       |        East or West Terminal is the Best"<< endl;
    cout <<".:::::::::::::::::::::*******::::::.       |"                                         << endl;
    cout <<"..::::::::::::::::::::::::***:::::..       |"                                         << endl;
    cout <<"...::::::::::::::::::::::::::::::...       |"                                         << endl;
    cout <<"                                           |\033[0m"                                         << endl;

// This part makes user Login or Sign up ...
    cout<<"\n\nDo you have a account[y/n]: "; cin>> option;
    //Choosing weither user will sign up or login
    if(option=='y'){
        login();
    }else if(option == 'n'){
        signup();
    }else{
        cout<<"Kindly choose one of the option!!!"<<endl;
    }
    return 0;
}


