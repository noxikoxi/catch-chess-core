#include<iostream>
#include<position.h>

int main(){
    Position p;

    p.add_piece(WHITE, KNIGHT, C2);
    p.add_piece(WHITE, KNIGHT, A1);
    p.add_piece(WHITE, KNIGHT, G1);
    p.print();

    return 0;
}