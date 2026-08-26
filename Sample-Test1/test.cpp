#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "benchmark.hpp"

TEST(SanityCheck, FrameworkWorks) {
    EXPECT_EQ(1, 1);
}

// 1. System Information Tests

TEST(SystemInfoTest, PrintInfoReturnsValidString) {
    std::string sysInfo = printinfo();

    // The string should not be empty
    EXPECT_FALSE(sysInfo.empty());

    // It should contain basic expected keywords based on your implementation
    EXPECT_NE(sysInfo.find("CPU"), std::string::npos);
    EXPECT_NE(sysInfo.find("Frequency:"), std::string::npos);
    EXPECT_NE(sysInfo.find("Logical Processors:"), std::string::npos);
}

 
// 2. Utility & Memory Tests
 
TEST(UtilityTest, GetRandomPlainGeneratesCorrectSize) {
    unsigned int length = 1024; // 1KB
    unsigned char* randomData = getRandomPlain(length);

    // Ensure the pointer is valid (memory was allocated)
    ASSERT_NE(randomData, nullptr);

    // Cleanup to prevent memory leaks in the test suite
    delete[] randomData;
}

 
// 3. Core Arithmetic Benchmark Tests
 
TEST(ArithmeticBenchmarkTest, ArithmOpReturnsCorrectVectorSize) {
    std::vector<double> results = arithm_op();

    // arithm_op() pushes exactly 6 elements:
    // [0] int_time, [1] int_cycles, [2] fp_time, [3] fp_cycles, [4] iops, [5] flops
    ASSERT_EQ(results.size(), 6);

    // Ensure IOPS and FLOPS are calculated as positive numbers
    EXPECT_GT(results[4], 0.0);
    EXPECT_GT(results[5], 0.0);
}

TEST(ArithmeticBenchmarkTest, IntegerScalingReturnsTenDataPoints) {
    std::vector<double> results = testArithmeticOperationsInt();

    // The loop goes from 100,000 to 1,000,000 with steps of 100,000 (10 steps)
    ASSERT_EQ(results.size(), 10);

    // Ensure the time recorded is positive
    for (double time : results) {
        EXPECT_GE(time, 0.0);
    }
}

TEST(ArithmeticBenchmarkTest, FPScalingReturnsTenDataPoints) {
    std::vector<double> results = testArithmeticOperationsFP();

    // The loop goes from 100 to 1000 with steps of 100 (10 steps)
    ASSERT_EQ(results.size(), 10);

    for (double time : results) {
        EXPECT_GE(time, 0.0);
    }
}

 
// 4. Memory Transfer Benchmark Tests
 
TEST(MemoryBenchmarkTest, MemTransferReturnsTenDataPoints) {
    std::vector<double> results = testMemTransfer();

    // The loop runs from i=1 to i<=10
    ASSERT_EQ(results.size(), 10);

    // Verify that copying memory actually took a non-negative amount of time
    for (double time : results) {
        EXPECT_GE(time, 0.0);
    }
}

 
// 5. Cryptography Benchmark Tests
 
TEST(CryptographyBenchmarkTest, AESScalingReturnsTenDataPoints) {
    std::vector<double> results = testAES();

    // The loop runs from 10MB to 100MB in steps of 10 (10 steps)
    ASSERT_EQ(results.size(), 10);

    // Verify that encryption actually took a non-negative amount of time
    for (double time : results) {
        EXPECT_GE(time, 0.0);
    }
}

 
// 6. Compression Benchmark Tests
 
TEST(CompressionBenchmarkTest, CompressionReturnsFiveDataPoints) {
    std::vector<double> results = testCompression();

    // The loop processes 5 sample files
    ASSERT_EQ(results.size(), 5);

    // Verify that compression took a non-negative amount of time
    for (double time : results) {
        EXPECT_GE(time, 0.0);
    }
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}