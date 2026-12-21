#include <iostream>
using namespace std;

enum Figura {
    Empty,
    Figure_L,
    Figure_I,
    Figure_N,
    Figure_SQ,
    Figure_T
};


void clearScreenANSI() {
    cout << "\033[2J\033[1;1H";
}

int main(int argc, char const *argv[])
{
    

    const int ROWS = 20;
    const int COLUMNS = 10;
    Figura tablero[ROWS][COLUMNS];

    while (true) {
        for(int h = 0; h < ROWS; h++)
        {
            for(int i = 0; i < ROWS; i++)
            {
                cout << "[" << "]";
                for(int j = 0; j < COLUMNS; j++)
                {
                    cout  << "[" << "]" ;
                }
                cout << endl;
            }
            
        }
        clearScreenANSI();
    }
    

    return 0;
}
