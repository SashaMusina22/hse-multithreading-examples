#include <gtest/gtest.h>
#include <vector>

#include "ApplyFunction.hpp"

TEST(ApplyFunctionTest, SingleThreadTransform)
{
    std::vector<int> data = {1,2,3,4};

    std::function<void(int&)> transform = [](int& x) {
    x *= 2;
};

    ApplyFunction(data, transform, 1);

    std::vector<int> expected = {2,4,6,8};

    EXPECT_EQ(data, expected);
}

TEST(ApplyFunctionTest, MultiThreadTransform)
{
    std::vector<int> data = {1,2,3,4,5,6};

    std::function<void(int&)> transform = [](int& x) {
    x += 10;
};

    ApplyFunction(data, transform, 3);

    std::vector<int> expected = {11,12,13,14,15,16};

    EXPECT_EQ(data, expected);
}

TEST(ApplyFunctionTest, ThreadCountGreaterThanElements)
{
    std::vector<int> data = {1,2,3};

    std::function<void(int&)> transform = [](int& x) {
    x *= 3;
};

    ApplyFunction(data, transform, 10);

    std::vector<int> expected = {3,6,9};

    EXPECT_EQ(data, expected);
}

TEST(ApplyFunctionTest, EmptyVector)
{
    std::vector<int> data;

    std::function<void(int&)> transform = [](int& x) {
        x += 1;
    };

    ApplyFunction(data, transform, 4);

    EXPECT_TRUE(data.empty());
}

TEST(ApplyFunctionTest, OneElement)
{
    std::vector<int> data = {5};

    std::function<void(int&)> transform = [](int& x) {
        x += 1;
    };

    ApplyFunction(data, transform, 10);

    std::vector<int> expected = {6};

    EXPECT_EQ(data, expected);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}