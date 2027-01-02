/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#ifndef C_STORAGE_H
#define C_STORAGE_H

#include <map>
#include "DatabaseControllers/MySQL_Controller.h"
#include <cppconn/prepared_statement.h>

#include "DatabaseControllers/MySQL_Controller.h"
#include "Input_Output/Share_DTO.h"
#include "LSSS/Share.h"
#include "Tools/Storage_Config.h"
#include "Triple_Type_DTO.h"
#include <string>
#include <vector>

class Converter_Storage
{

public:
  Converter_Storage()= default;

  /* Prevent use of these */
  Converter_Storage(const Converter_Storage &)= delete;

  Converter_Storage &operator=(const Converter_Storage &)= delete;

  static shared_ptr<Converter_Storage> create_from_config_file(unsigned int player_number);

  virtual vector<Share_DTO> read(unsigned int number_of_elements,
                                 const Triple_Type_DTO &triple_type_dto, unsigned int element_id, unsigned int player_number)= 0;

  virtual void save_batch(const vector<Share> &shares,
                          const unsigned int &type_id,
                          const unsigned int &player_number)= 0;

  virtual vector<Share_DTO> read(const unsigned int &number_of_elements,
                                 const unsigned int &type_id,
                                 const unsigned int element_id, const unsigned int player_number)= 0;

  virtual vector<Share_DTO> read_then_delete(const unsigned int &number_of_elements,
                                             const unsigned int &type_id,
                                             const unsigned int element_id, const unsigned int player_number)= 0;

  virtual vector<Share_DTO> read_then_delete(unsigned int number_of_elements,
                                             const Triple_Type_DTO &triple_type_dto, unsigned int element_id, unsigned int player_number)= 0;

  // This thread (of number_of_threads) reads only its own part of every channel, see Thread_Windows.h
  void set_thread(unsigned int thread, unsigned int threads)
  {
    thread_number= thread;
    number_of_threads= threads;
  }
  // Call before the first read of a channel; group = shares per element.
  // Returns the row count the split was made from, or -1 when nothing was split now
  virtual long use_thread_window(unsigned int channel, unsigned int group, unsigned int player_number)= 0;

  // All rows of the channel, also those of other threads
  virtual long count(unsigned int channel, unsigned int player_number)= 0;

  // Online run: also split, and so count, for one thread. Throws when the storage can bring erased rows back
  virtual void use_online()= 0;

  virtual ~Converter_Storage()= default;

protected:
  unsigned int thread_number= 0;
  unsigned int number_of_threads= 1;
  bool count_always= false;

};

class MySQL_Converter_Storage : public Converter_Storage
{
  shared_ptr<MySQL_Controller> controller;
  int insert_batch_size;
  map<unsigned int, pair<int, int>> my_windows; // channel -> (id before the part, last id of the part)
  pair<int, int> window_for(unsigned int channel) const;
  vector<Share_DTO> select_shares(unsigned int number_of_elements, unsigned int channel, unsigned int element_id,
                                  unsigned int player_number,
                                  bool lock= false);
  void delete_shares(unsigned int number_of_elements, unsigned int channel, unsigned int element_id,
                     unsigned int player_number);
  // Both in one transaction, so no other connection can read the same rows
  vector<Share_DTO> take_shares(unsigned int number_of_elements, unsigned int channel, unsigned int element_id,
                                unsigned int player_number);

public:
  long count(unsigned int channel, unsigned int player_number) override;
  void use_online() override;
  long use_thread_window(unsigned int channel, unsigned int group, unsigned int player_number) override;
  explicit MySQL_Converter_Storage(shared_ptr<MySQL_Controller> controller, int insert_batch_size) : controller(
                                                                                                         controller),
                                                                                                     insert_batch_size(insert_batch_size) {}
  vector<Share_DTO> read(unsigned int number_of_triples,
                         const Triple_Type_DTO &triple_type_dto, unsigned int element_id,
                         unsigned int player_number) override;

  void save_batch(const vector<Share> &shares,
                  const unsigned int &type_id,
                  const unsigned int &player_number) override;

  vector<Share_DTO> read(const unsigned int &number_of_elements,
                         const unsigned int &type_id,
                         const unsigned int element_id, const unsigned int player_number) override;

  vector<Share_DTO> read_then_delete(const unsigned int &number_of_elements,
                                     const unsigned int &type_id,
                                     const unsigned int element_id, const unsigned int player_number) override;

  vector<Share_DTO> read_then_delete(unsigned int number_of_triples,
                                     const Triple_Type_DTO &triple_type_dto, unsigned int element_id,
                                     unsigned int player_number) override;
};

#endif // C_STORAGE_H
