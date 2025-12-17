#ifndef UTILS_H
#define UTILS_H

#include <functional>
#include <string>

void render_board(const std::function<std::string(int)>& get_content);

#endif // UTILS_H
