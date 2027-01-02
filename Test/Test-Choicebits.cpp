/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#define CATCH_CONFIG_MAIN

#include <catch2/catch.hpp>
#include "OT/COT.h"
#include "OT/Choicebits.h"
#include "Exceptions/Exceptions.h"

using namespace std;

void remove_file_content(const string &file_name){
    ofstream output;
    output.open(file_name, ofstream::trunc);
    output.close();
}

TEST_CASE("should fail if choicebits file does not exist"){
    string file_name;
    file_name = "a_file_that_does_not_exists";
    PRNG pseudoRandomNumberGenerator;
    pseudoRandomNumberGenerator.ReSeed(20000);

    CHECK_THROWS_AS(Choicebits::create(file_name, pseudoRandomNumberGenerator), file_error);
}

TEST_CASE("should generate new choicebits if file is empty"){
    string file_name;
    file_name = "Test/sample-files-for-testing/an-empty-file";
    remove_file_content(file_name);
    PRNG pseudoRandomNumberGenerator;
    pseudoRandomNumberGenerator.ReSeed(20000);

    Choicebits::create(file_name, pseudoRandomNumberGenerator);

    REQUIRE(file_is_not_empty(file_name));
}

TEST_CASE("should read content of choicebit config file when not empty"){
    string file_name;
    file_name = "Test/sample-files-for-testing/a-file-with-choicebits";
    PRNG pseudoRandomNumberGenerator;
    pseudoRandomNumberGenerator.ReSeed(20000);

    auto bits = Choicebits::create(file_name, pseudoRandomNumberGenerator);
    // 0 1 1, then i*i/3 mod 2 for i = 0..124: OT_comp_sec bits, the only size accepted
    vector<int> expected_result{0, 1, 1};
    for (int i = 0; i < 125; i++)
    {
        expected_result.push_back((i * i / 3) % 2);
    }

    REQUIRE(bits->to_vector() == expected_result);
}

TEST_CASE("should put choice bit i at bit i of Delta"){
    gf2n::init_field(OT_comp_sec);
    for (unsigned int i : {0u, 1u, 7u, 8u, 63u, 64u, 127u})
    {
        vector<int> bits(OT_comp_sec, 0);
        bits[i] = 1;
        gf2n one, expected;
        one.assign_one();
        expected.SHL(one, i);
        REQUIRE(Delta_from_choicebits(bits) == expected);
    }
}

TEST_CASE("should refuse a choicebit config file with too few bits"){
    PRNG pseudoRandomNumberGenerator;
    pseudoRandomNumberGenerator.ReSeed(20000);

    CHECK_THROWS_AS(Choicebits::create("Test/sample-files-for-testing/a-file-with-too-few-choicebits", pseudoRandomNumberGenerator), file_error);
}
