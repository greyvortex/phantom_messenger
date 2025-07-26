#include <ncurses.h>
#include <iostream>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
using namespace std;

class clientauth{

    public:
      clientauth(){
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
      }

};

int main(){

  clientauth auth;
  return 0;
}


