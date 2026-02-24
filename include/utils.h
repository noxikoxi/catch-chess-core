#ifndef UTILS_H
#define UTILS_H

#include <functional>
#include <string>

void render_board(const std::function<std::string(int)>& get_content);
std::string sq_to_str(int sq);

#endif // UTILS_H
