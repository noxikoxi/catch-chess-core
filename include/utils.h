#ifndef CHESS_CORE_UTILS_H
#define CHESS_CORE_UTILS_H

#include <functional>
#include <string>

void render_board(const std::function<std::string(int)>& get_content);
std::string sq_to_str(int sq);

#endif // CHESS_CORE_UTILS_H
