#pragma optimize( "", off )
#include <stdio.h>
#include <intrin.h>
#include <windows.h>
#include <chrono>
#include <iostream>
#include <vector>
#include <thread>
#include <atomic>
#include <random>
#include <fstream>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include "aes.hpp"
#include "lz4.h"
#include "lz4frame.h"
#include <filesystem>

std::string printinfo();
std::vector<double> arithm_op();
unsigned char* getRandomPlain(unsigned int length);
std::vector<double> testAES();
bool compress(const char* inputPath, const char* outputPath);
std::vector<double> testArithmeticOperationsInt();
std::vector<double> testArithmeticOperationsFP();
std::vector<double> testCompression();
std::vector<double> testMemTransfer();