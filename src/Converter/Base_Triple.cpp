/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

//
// Created by Ajith Suresh on 13/03/2024.
//
#include "Base_Triple.h"

void Base_Triple::initialize(const bigint &p) 
{
    // p is being passed so that in the future we can implement the matrix extraction from files.
    (void) p;

    /* 
     * USE INTEGERS IN THE RANGE AS ID [70000,80000) 
     * (Next multiple of 10^4 after the INTEGER RANGE 65536)
     */

    // CLASSIC_BEAVER
    Beaver_Type = Triple_Type_DTO(70000);
    last_retrieved_index_per_channel.insert(make_pair(70000, 0));

    /* MATRIX TRIPLE TYPES */

    // LENET_1_1
    auto TT= Triple_Type_DTO(777777, 25, 2, 9, 4, 9, 2);
    Matrix_Triple_Types.insert(make_pair(777777, TT));
    last_retrieved_index_per_channel.insert(make_pair(777777, 0));

    // PRUNED_RESNET_TRIPLE
    TT= NN_Triple_Type_DTO(777778, 5, 5, 2, 3, 3, 2, 1,0);
    Matrix_Triple_Types.insert(make_pair(777778, TT));
    last_retrieved_index_per_channel.insert(make_pair(777778, 0));

    // NON_SQUARE_TRIPLE: width 6, height 4, kernel 2 high and 3 wide, 2 inputs, 3 outputs
    TT= NN_Triple_Type_DTO(777779, 6, 4, 2, 2, 3, 3, 1, 0);
    Matrix_Triple_Types.insert(make_pair(777779, TT));
    last_retrieved_index_per_channel.insert(make_pair(777779, 0));

    // LENET, full and small: the five layers of Programs/obliv_nn_lenet, three convolutions and two fully connected layers
    for (auto &T : {Triple_Type_DTO(NN_Triple_Type_DTO(777780, 32, 32, 1, 5, 5, 6, 1, 0)),
                    Triple_Type_DTO(NN_Triple_Type_DTO(777781, 14, 14, 6, 5, 5, 16, 1, 0)),
                    Triple_Type_DTO(NN_Triple_Type_DTO(777782, 5, 5, 16, 5, 5, 120, 1, 0)),
                    Triple_Type_DTO(777783, 1, 120, 120, 84, 1, 84),
                    Triple_Type_DTO(777784, 1, 84, 84, 10, 1, 10),
                    Triple_Type_DTO(NN_Triple_Type_DTO(777785, 14, 14, 1, 3, 3, 5, 1, 0)),
                    Triple_Type_DTO(NN_Triple_Type_DTO(777786, 6, 6, 5, 3, 3, 10, 1, 0)),
                    Triple_Type_DTO(NN_Triple_Type_DTO(777787, 2, 2, 10, 2, 2, 40, 1, 0)),
                    Triple_Type_DTO(777788, 1, 40, 40, 24, 1, 24),
                    Triple_Type_DTO(777789, 1, 24, 24, 10, 1, 10)})
    {
        Matrix_Triple_Types.insert(make_pair(T.get_id(), T));
        last_retrieved_index_per_channel.insert(make_pair(T.get_id(), 0));
    }

    // SHUFFLE: a part of a permutation matrix times a part of the data (Compiler/permutation_lib.py)
    for (auto &T : {Triple_Type_DTO(777770, 16, 16, 16, 16, 16, 16),
                    Triple_Type_DTO(777771, 128, 128, 128, 16, 128, 16)})
    {
        Matrix_Triple_Types.insert(make_pair(T.get_id(), T));
        last_retrieved_index_per_channel.insert(make_pair(T.get_id(), 0));
    }

    /* CUSTOM TYPES GO BELOW THIS LINE*/

}
