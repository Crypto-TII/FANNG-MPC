#!/usr/bin/env python3
# Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
#
# Case C5: mock dealers for the real FANNG-MPC-Converter. Runs inside the converter image
# (docker/converter.Dockerfile), from its proj/ folder, next to a MySQL server with an empty root
# password (test only), or with the one in MYSQL_ROOT_PASSWORD (Scripts/demo-converter.sh):
#
#   python3 /fanng/Scripts/mock-dealers.py --set /fanng/set --out /out/triples.sql
#
# (docker/run-case.sh C5 mounts Scripts/ at /fanng/Scripts and Auto-Test-Data/18 at /fanng/set.)
#
# 1. Makes valid convolution triples (C = conv(A, B), as Scripts/mock-converter.py) for types
#    777777 to 777779 and splits each value, and its MAC under the set's key, over the converter's
#    three test dealers. The dealers' MAC key shares add up to the set's key (MKey-0 + MKey-1).
# 2. Runs the converter's super dealer, dealers, model owner and client, as its end2end_test.py.
# 3. Checks that client + model owner shares give back the dealers' values, their MACs and the key.
# 4. Writes the client's (player 0) and the model owner's (player 1) shares as SQL for FANNG's
#    `share` table, in order, values in [0, p).
# Test data only: the MAC key comes from the test set, or is new with --new-key; no share or key is printed.
import argparse
import functools
import importlib.util
import os
import random
import sys

import mysql.connector
import yaml

sys.path.insert(0, os.path.join(os.getcwd(), 'scripts'))
import conf  # noqa: E402  (copies the converter's 3p test config into config/)
import end2end_test as e2e  # noqa: E402
import fill_db  # noqa: E402
from create_keys import create_all_keys  # noqa: E402
from utils import get_connection, set_search_path, modify_config_per_test  # noqa: E402

P = conf.P
MYSQL = conf.db_engine.mysql.value
# The converter reads the dimensions from the name: w, h, s, kh, kw, s_, stride, padding for PRUNEDRESNET.
NAMES = {777777: 'LENET11_25_2_9_4_9_2', 777778: 'PRUNEDRESNET_5_5_2_3_3_2_1_0',  # 104 values each
         777779: 'PRUNEDRESNET_6_4_2_2_3_3_1_0'}  # 120 values


def use_password(password):
    """The converter's scripts connect without a password, its programs read theirs from config.yaml."""
    mysql.connector.connect = functools.partial(mysql.connector.connect, password=password)
    with open('config/config.yaml') as f:
        config = yaml.safe_load(f)
    for entry in sum(config.values(), []):
        for k in entry:
            if k.endswith(('mysql_password', 'mysql_pwd')):
                entry[k] = password
    with open('config/config.yaml', 'w') as f:
        yaml.dump(config, f)


def signed(v):
    """The converter holds values in (-p/2, p/2]."""
    v %= P
    return v - P if v > P // 2 else v


def split(x, n, rng):
    parts = [rng.randrange(P) for _ in range(n - 1)]
    return parts + [(x - sum(parts)) % P]


def load_mock(path):
    spec = importlib.util.spec_from_file_location('mock_converter', path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def plain_values(mock, count, corrupt, rng):
    """Values per batch, in the order fill_db.create_dealer_db lays out the dealers' rows."""
    per_batch = {}
    for b in conf.batch:
        vals = []
        for m in [t for t in conf.types_per_model if t['model_id'] == b['model_id']]:
            for n in range(count):
                v = mock.triple(P, mock.TYPES[m['material_type_id']], rng)
                if corrupt and n == 0:
                    v[-1] = (v[-1] + 1) % P  # first C of each type, as mock-converter.py --corrupt
                vals += v
        per_batch[b['batch_id']] = vals
    return per_batch


def write_dealer_files(per_batch, alpha, rng):
    ids = conf.dealer_ids
    rows = {d: [] for d in ids}
    for b in conf.batch:
        for x in per_batch[b['batch_id']]:
            s, m = split(x, len(ids), rng), split(alpha * x, len(ids), rng)
            for i, d in enumerate(ids):
                rows[d].append((s[i], m[i]))
    for d in ids:
        with open('../unittest/%s_test/dealer_%d_shares.txt' % (conf.test_mode, d), 'w') as f:
            for r, (s, m) in enumerate(rows[d], 1):
                f.write('%d\t%d\t%d\n' % (r, signed(s), signed(m)))


def query(actor, sql):
    conn, cur = get_connection(actor, MYSQL)
    set_search_path(cur, actor, MYSQL)
    cur.execute(sql)
    out = cur.fetchall()
    conn.close()
    return out


def run_converter():
    e2e.super_dealer_process = e2e.launch_super_dealer()
    e2e.sleep(2)
    for d in conf.dealer_ids:
        e2e.dealer_process.append(e2e.launch_dealer(d))
        e2e.sleep(1)
    e2e.model_owner_process = e2e.launch_model_owner()
    e2e.sleep(2)
    client = e2e.launch_client()
    rc = client.wait(timeout=300)
    e2e.wait_for_mo(MYSQL)
    e2e.handle_exit()
    if rc != 0:
        sys.exit('converter client exited with %d' % rc)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--set', required=True, help='FANNG test set folder (SharingData.txt, MKey-*.key)')
    ap.add_argument('--out', required=True, help='SQL file for FANNG\'s share table')
    ap.add_argument('--count', type=int, default=6, help='triples per type (Programs/test_converter_triples)')
    ap.add_argument('--corrupt', action='store_true', help='one wrong C per type (negative test)')
    ap.add_argument('--new-key', metavar='FOLDER', help='the dealers use a fresh random MAC key; the two shares of it that the '
                                                        'converter gives out go there, for Scripts/install-mac-key.py')
    args = ap.parse_args()
    if os.environ.get('MYSQL_ROOT_PASSWORD'):
        use_password(os.environ['MYSQL_ROOT_PASSWORD'])

    here = os.path.dirname(os.path.abspath(__file__))
    mock = load_mock(os.path.join(here, 'mock-converter.py'))
    assert mock.read_int(os.path.join(args.set, 'SharingData.txt')) == P, 'set and converter primes differ'
    rng = random.SystemRandom()
    alpha = rng.randrange(P) if args.new_key else sum(
        mock.read_int(os.path.join(args.set, 'MKey-%d.key' % i)) for i in (0, 1)) % P

    # Only the convolution types, for the model the client asks for (model 1).
    conf.types_per_model[:] = [{'model_id': 1, 'num_materials': args.count, 'material_type_id': t,
                                'material_type': NAMES[t]} for t in sorted(NAMES)]
    per_batch = plain_values(mock, args.count, args.corrupt, rng)
    fill_db.generate_dummy_materials = lambda: write_dealer_files(per_batch, alpha, rng)

    conn, cur = get_connection(conf.actor.dealer.value, MYSQL)
    conf.run_sql('../db_scripts/schema_files/dealer_db_schema_mysql.sql', cur, conn)
    conn.close()
    create_all_keys(conf.build_dir)
    fill_db.create_and_fill_db(MYSQL)
    keys = split(alpha, len(conf.dealer_ids), rng)
    for d, k in zip(conf.dealer_ids, keys):
        conn, cur = get_connection(conf.actor.dealer.value, MYSQL)
        cur.execute('UPDATE `dealer_%d`.batch SET mac_key_share = %%s' % d, (str(signed(k)),))
        conn.commit()
        conn.close()
    modify_config_per_test('0', MYSQL)
    run_converter()

    # Check the converter's output against the plain values.
    mo, cl = conf.actor.model_owner.value, conf.actor.client.value
    batch_id, mo_key = query(mo, 'SELECT batch_id, mac_key_share FROM batch')[0][:2]
    cl_key = query(cl, 'SELECT mac_key_share FROM batch')[0][0]
    assert (int(mo_key) + int(cl_key)) % P == alpha, 'MAC key shares do not add up to the dealers\' key'
    if args.new_key:
        for i, k in enumerate((cl_key, mo_key)):
            with open(os.path.join(args.new_key, 'MKey-%d.key' % i), 'w') as f:
                f.write('%d\n' % int(k))  # as the converter gives it, in (-p/2, p/2]
    mo_rows = query(mo, 'SELECT share, mac_share FROM share ORDER BY share_id')
    cl_rows = query(cl, 'SELECT share, mac_share FROM share ORDER BY share_id')
    want = per_batch[str(batch_id)]
    assert len(mo_rows) == len(cl_rows) == len(want), 'row counts differ'
    for x, (s0, m0), (s1, m1) in zip(want, cl_rows, mo_rows):
        assert (int(s0) + int(s1)) % P == x, 'a value does not reconstruct'
        assert (int(m0) + int(m1)) % P == alpha * x % P, 'a MAC does not reconstruct'
    print('CONVERTER-RUN-OK batch %s: %d values and their MACs reconstruct' % (batch_id, len(want)))

    # Rows for FANNG, per type in batch order.
    types = query(mo, 'SELECT material_type_id, start_row, end_row FROM types_per_batch '
                      'WHERE batch_id = %d ORDER BY order_in_batch' % batch_id)
    with open(args.out, 'w') as f:
        for player, rows in ((0, cl_rows), (1, mo_rows)):
            start = 0
            for t, a, b in types:
                part = rows[start:start + b - a]
                start += b - a
                f.write('INSERT INTO share (PLAYER, CHANNEL, SHARE, MAC_SHARE) VALUES\n')
                f.write(',\n'.join("(%d, %d, '%d', '%d')" % (player, t, int(s) % P, int(m) % P)
                                   for s, m in part) + ';\n')
    print('SQL for FANNG written: %d rows per player' % len(want))


if __name__ == '__main__':
    main()
