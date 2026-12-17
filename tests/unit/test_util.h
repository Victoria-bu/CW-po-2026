#pragma once
#include <iostream>
#include <stdexcept>
#include <string>
#define CHECK(condition) do { if (!(condition)) throw std::runtime_error(std::string(__FILE__) + ":" + std::to_string(__LINE__) + " CHECK failed: " #condition); } while (0)
#define RUN(test) do { std::cout << "[ RUN ] " #test "\n"; test(); std::cout << "[ OK  ] " #test "\n"; } while (0)
