# Storage config file

A storage config file is required for each party. They are located in the **Data** directory and must follow this name pattern: `StorageConfig-P{player-number}.txt`.

It sets where offline garbling, preprocessed material and the batches of [offline and online runs](offline-online.md) are stored. Input and output (WIP) will use it later.

The supported parameters are:
- **Storage_type**: _MySQLDatabase_ or _FileSystem_. Beaver triples, matrix triples, bounded randomness and daBits (`OTRIPLE`, `OSRAND`, `LOADTRIPLE`, `LOADSRAND`, `LOADCT`, `ODABIT`, `LOADDABIT`) need _MySQLDatabase_; with _FileSystem_ they stop with an error that names Storage_type=MySQLDatabase.  
- **MySQL_url**
- **MySQL_user**
- **MySQL_password**
- **MySQL_database**
- **MySQL_insert_batch_size**
- **File_system_storage_directory**: The directory should exist already. If is not provided or is left empty, files will be written in the project root.   

The values must be written in separate lines. `MySQL_insert_batch_size` is 750 by default. `OGC` and `ODABIT` stop if it is above 1000.

## Input/Output (WIP)
Input output storage type is meant to be selected with storage files in the future. 

If the selected Input/Output system is databases, make sure your storage config files have the following properties:
```
MySQL_url=tcp://127.0.0.1:3306
MySQL_user=root
MySQL_password=password
MySQL_database=mpclib-database-test
```


## Garbling Offline
Sample config file using MySQL database storage:
```
Storage_type=MySQLDatabase
MySQL_url=tcp://127.0.0.1:3306
MySQL_user=root
MySQL_password=password
MySQL_database=mpclib-database-test
```

Sample config file using file system storage:
```
Storage_type=FileSystem
File_system_storage_directory=/path/to/private/storage
```
The test sets use `Data`. For real data use a folder outside `Data/`, where the keys are, and one per player.
