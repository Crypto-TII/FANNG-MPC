# Database set up
## With docker compose
Copy [.env.sample](../.env.sample) to `.env`, both in the root folder of the project, and set `MYSQL_ROOT_PASSWORD`. Then start MySQL from the root folder:

```bash
docker compose --profile db up -d --wait db
```

On the first start it creates all databases and tables listed below. No port is published: only containers of the same Compose project reach it, as host `db`. To stop it and delete its data: `docker compose --profile db down -v`.

## On your own MySQL server

To create the schemas and tables, there is a script [here](../database/setup-mpclib-database.sh).
It will create 11 databases, all of them with the tables needed for both the Input/Output database system and the Offline Garbling feature, and for stored material.
Run it from the root folder of the project:

```bash
sh ./database/setup-mpclib-database.sh
```

The script needs the `mysql` client and these environment variables, set before you run it:
```bash
export MYSQL_HOST_URL="127.0.0.1"
export MYSQL_PORT=3306
export MYSQL_ROOT_USER="root"
export MYSQL_ROOT_PASSWORD="<your-password>"
```

The databases:
- mpclib-database-test → _testing purpose database_
- mpclib-database-0 →  _production database_
- mpclib-database-1 → _production database_
- mpclib-database-2 → _production database_
- mpclib-database-3 → _production database_
- mpclib-database-4 → _production database_
- mpclib-database-dev-0 → _development database_
- mpclib-database-dev-1 → _development database_
- mpclib-database-dev-2 → _development database_
- mpclib-database-dev-3 → _development database_
- mpclib-database-dev-4 → _development database_

## Only the tables
You can also create the databases on your own (or use an existing one) and load only the tables into them:

- [io schema](../database/schema-io.sql)
- [gc schema](../database/schema-gc.sql)

A database made before stored offline material needs [upgrade-material.sql](../database/upgrade-material.sql) once, see [offline-online.md](offline-online.md).

## Testing database
A single database could be set up for running the database dependent tests.
This means that in testing environments such as Jenkins all the database config files for each player would have to contain the same test database parameters. In other words, all the database config files will have the same content.
