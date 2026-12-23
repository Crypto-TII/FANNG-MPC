/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

// Errors about Data/StorageConfig-P<i>.txt name the line and never show its text: it can hold a password.
#include "Tools/Storage_Config.h"
#include <cstdio>

const string secret= "hunter2secret";
const unsigned int player= 987654;
int bad= 0;

// The file is wrong: the error must name the line and not hold the password
void rejects(const string &text, unsigned int line)
{
  string file= "Data/StorageConfig-P" + to_string(player) + ".txt", msg= "accepted";
  ofstream(file) << text;
  try
    {
      Storage_Config config(player);
    }
  catch (exception &e)
    {
      msg= e.what();
    }
  remove(file.c_str());
  bool ok= msg.find(secret) == string::npos && msg.find("line " + to_string(line) + " ") != string::npos;
  cout << (ok ? "ok: " : "FAIL: ") << msg << endl;
  bad+= !ok;
}

int main()
{
  rejects("MySQL_user=u\nMySQL_pasword=" + secret + "\n", 2);  // mistyped key
  rejects("MySQL_password " + secret + "\n", 1);               // no '='
  rejects("MySQL_password " + secret + "=\n", 1);              // the only '=' is in the password
  rejects("MySQL_password=x\n" + secret + "==\n", 2);          // password broken over two lines
  rejects("Storage_type=" + secret + "\n", 1);                 // value in the wrong place
  return bad != 0;
}
