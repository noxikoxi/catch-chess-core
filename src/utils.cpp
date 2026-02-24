#include <string>
#include <iostream>
#include <functional>

using namespace std;

void render_board(const function<string(int)>& get_content) {
    const std::string board_top    = "  ┌───┬───┬───┬───┬───┬───┬───┬───┐";
    const std::string board_middle = "  ├───┼───┼───┼───┼───┼───┼───┼───┤";
    const std::string board_bottom = "  └───┴───┴───┴───┴───┴───┴───┴───┘";

    cout << "\n" << board_top << "\n";

    for (int row = 7; row >= 0; --row) {
        cout << row + 1 <<  " │";
        for (int col = 0; col < 8; ++col) {
            cout << " " << get_content(row * 8 + col) << " │";
        }
        cout << "\n";
        if (row > 0) cout << board_middle << "\n";
    }
    cout << board_bottom << "\n";
    cout << "    a   b   c   d   e   f   g   h\n\n";
}

std::string sq_to_str(const int sq) {
    if (sq < 0 || sq > 64) return "Invalid square!";
    std::string str;
    str += static_cast<char>('a' + (sq % 8));
    str += static_cast<char>('1' + (sq / 8));
    return str;
}