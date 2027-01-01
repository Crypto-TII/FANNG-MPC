/*
Copyright (c) 2024, Technology Innovation Institute, Yas Island, Abu Dhabi, United Arab Emirates.
*/

#include "DPF.h"
#include "LSSS/Open_Protocol.h"
#include "Material_Run.h"
#include "Material_Use.h"
#include "Tools/Crypto.h"
#include "Tools/Fault.h"
#include "Tools/aes.h"
#include "config.h"
#include "offline_data.h"
#include <atomic>
#include <cstring>

extern vector<sacrificed_data> SacrificeD;

namespace
{
struct Block // vector<__m128i> gives a warning
{
  __m128i x;
};

/* Fixed and public AES keys: the first two make the left and the right half of G, the others Conv.
 * Conv has a key of its own for each block of its output.
 */
struct Fixed_Keys
{
  static const unsigned int conv= 16;
  alignas(16) uint8_t key[2 + conv][176];

  Fixed_Keys()
  {
    for (unsigned int i= 0; i < 2 + conv; i++)
      {
        aes_schedule(key[i], (const uint8_t *) Hash("FANNG-MPC DPF key " + to_string(i)).data());
      }
  }
};

const Fixed_Keys &fixed_keys()
{
  static const Fixed_Keys keys;
  return keys;
}

// y= AES(x) xor x
void hash_blocks(Block *y, const Block *x, size_t count, const uint8_t *key)
{
  size_t i= 0;
  for (; i + 8 <= count; i+= 8)
    {
      __m128i in[8], out[8];
      memcpy(in, x + i, sizeof(in));
      ecb_aes_128_encrypt<8>(out, in, key);
      for (unsigned int j= 0; j < 8; j++)
        {
          y[i + j].x= _mm_xor_si128(out[j], in[j]);
        }
    }
  for (; i < count; i++)
    {
      y[i].x= _mm_xor_si128(aes_128_encrypt(x[i].x, key), x[i].x);
    }
}

/* A node of the tree is a seed of 127 bits with the control bit as its lowest bit. A correction word is
 * the correction of the seed, with the one of the left control bit as its lowest bit, then a byte
 * with the one of the right control bit.
 */
const size_t correction_size= 17;

const __m128i low_bit= _mm_set_epi64x(0, 1);

Block seed_of(const Block &node)
{
  return {_mm_andnot_si128(low_bit, node.x)};
}

// All bits equal to the control bit
__m128i control_mask(const Block &node)
{
  return _mm_sub_epi64(_mm_setzero_si128(), _mm_and_si128(_mm_unpacklo_epi64(node.x, node.x), _mm_set1_epi64x(1)));
}

Block root(const uint8_t *seed, unsigned int player)
{
  return {_mm_or_si128(seed_of({_mm_loadu_si128((const __m128i *) seed)}).x, _mm_set_epi64x(0, player))};
}

__m128i correction(const uint8_t *at, unsigned int side)
{
  const Block left= {_mm_loadu_si128((const __m128i *) at)};
  return side == 0 ? left.x : _mm_or_si128(seed_of(left).x, _mm_set_epi64x(0, at[16]));
}

// How many blocks of AES make one field element: 128 bits more than p, rounded up
unsigned int conv_blocks()
{
  return (numBits(gfp::pr()) + 2 * 128 - 1) / 128;
}

/* Conv: DPF_Item::width() field elements for each seed. The bytes of an element are a number, lowest first,
 * taken modulo p. It is a sum of parts below 2^(64 t), and as raw limbs a part is worth part / 2^(64 t):
 * so a multiplication by a power of 2^(64 t) reduces it, without a division.
 */
void convert(gfp *out, const Block *seeds, size_t count)
{
  const unsigned int width= DPF_Item::width(), blocks= conv_blocks(), size= gfp::size(), parts= (blocks * 16 + size - 1) / size;
  if (width * blocks > Fixed_Keys::conv)
    {
      throw runtime_error("DPF: too many MAC keys");
    }
  static thread_local vector<gfp> powers;
  if (powers.empty())
    {
      const gfp R(bigint(bigint(1) << (8 * size)));
      powers.assign(parts, R);
      for (unsigned int i= 1; i < parts; i++)
        {
          powers[i].mul(powers[i - 1], R);
        }
    }
  const size_t slice= 512;
  vector<Block> raw(blocks * slice);
  vector<char> bytes(parts * size, 0);
  vector<gfp> part(parts);
  for (size_t done= 0; done < count; done+= slice)
    {
      const size_t now= min(slice, count - done);
      for (unsigned int k= 0; k < width; k++)
        {
          for (unsigned int b= 0; b < blocks; b++)
            {
              hash_blocks(&raw[b * slice], seeds + done, now, fixed_keys().key[2 + k * blocks + b]);
            }
          for (size_t i= 0; i < now; i++)
            {
              for (unsigned int b= 0; b < blocks; b++)
                {
                  memcpy(&bytes[16 * b], &raw[b * slice + i], 16);
                }
              gfp &sum= out[(done + i) * width + k];
              sum.assign_zero();
              for (unsigned int j= 0; j < parts; j++)
                {
                  part[j].assign(&bytes[j * size]);
                  part[j].mul(powers[j]);
                  sum.add(part[j]);
                }
            }
        }
    }
}

const uint8_t *next_bytes(const string &s, size_t &at, size_t length)
{
  if (at > s.size() || length > s.size() - at)
    {
      throw runtime_error("a stored block has the wrong length");
    }
  at+= length;
  return (const uint8_t *) s.data() + at - length;
}

void write_share(string &s, const Share &x)
{
  vector<uint8_t> bytes(Share::size(x.get_player()));
  x.output(bytes.data());
  s.append((const char *) bytes.data(), bytes.size());
}

Share read_share(const string &s, size_t &at, unsigned int player)
{
  const uint8_t *from= next_bytes(s, at, Share::size(player));
  if (*from != player)
    {
      throw runtime_error("a stored block belongs to another player");
    }
  Share x(player);
  x.input(from);
  return x;
}

const size_t random_id_size= 16;
} // namespace

void DPF_Item::evaluate(gfp *out, unsigned int first, unsigned int count) const
{
  if (!table.empty())
    {
      copy(table.begin() + (size_t) first * width(), table.begin() + ((size_t) first + count) * width(), out);
      return;
    }
  const unsigned int player= r.get_player(), last= first + count - 1;
  const uint8_t *word= (const uint8_t *) common.data();
  // The nodes of one level that lead to the leaves first, ..., last
  vector<Block> nodes= {root(seed, player)}, children, in(count / 2 + 1), hashed(count / 2 + 1);
  unsigned int start= 0; // number of nodes[0] in its level
  for (unsigned int l= 0; l < n; l++, word+= correction_size)
    {
      const unsigned int from= first >> (n - l - 1), to= last >> (n - l - 1);
      children.resize(to - from + 1);
      for (unsigned int side= 0; side < 2; side++)
        {
          const __m128i correct= correction(word, side);
          size_t m= 0;
          for (unsigned int c= from + ((from ^ side) & 1); c <= to; c+= 2)
            {
              in[m++]= seed_of(nodes[(c >> 1) - start]);
            }
          hash_blocks(hashed.data(), in.data(), m, fixed_keys().key[side]);
          m= 0;
          for (unsigned int c= from + ((from ^ side) & 1); c <= to; c+= 2)
            {
              children[c - from].x= _mm_xor_si128(hashed[m++].x, _mm_and_si128(correct, control_mask(nodes[(c >> 1) - start])));
            }
        }
      nodes.swap(children);
      start= from;
    }

  // (-1)^player (Conv(seed) + control bit * W)
  vector<Block> seeds(count);
  for (unsigned int i= 0; i < count; i++)
    {
      seeds[i]= seed_of(nodes[i]);
    }
  convert(out, seeds.data(), count);
  const unsigned int limbs= gfp::t();
  vector<uint64_t> W(width() * limbs), masked(limbs);
  memcpy(W.data(), word, W.size() * sizeof(uint64_t));
  gfp w, zero;
  for (unsigned int i= 0; i < count; i++)
    {
      const uint64_t mask= _mm_cvtsi128_si64(control_mask(nodes[i]));
      for (unsigned int k= 0; k < width(); k++, out++)
        {
          for (unsigned int j= 0; j < limbs; j++)
            {
              masked[j]= W[k * limbs + j] & mask;
            }
          w.assign((const char *) masked.data());
          out->add(w);
          if (player == 1)
            {
              out->sub(zero, *out);
            }
        }
    }
}

void DPF_Item::make_keys(DPF_Item (&items)[2], unsigned int r, const vector<gfp> &values, const uint8_t (&seeds)[2][16])
{
  const unsigned int n= items[0].n;
  Block node[2];
  string common;
  for (unsigned int i= 0; i < 2; i++)
    {
      memcpy(items[i].seed, seeds[i], 16);
      node[i]= root(seeds[i], i);
    }
  for (unsigned int l= 0; l < n; l++)
    {
      const unsigned int bit= (r >> (n - l - 1)) & 1;
      Block half[2][2]; // by player and side
      for (unsigned int i= 0; i < 2; i++)
        {
          const Block seed= seed_of(node[i]);
          hash_blocks(&half[i][0], &seed, 1, fixed_keys().key[0]);
          hash_blocks(&half[i][1], &seed, 1, fixed_keys().key[1]);
        }
      auto control= [&](unsigned int side) {
        return (_mm_cvtsi128_si64(_mm_xor_si128(half[0][side].x, half[1][side].x)) & 1) ^ bit ^ side ^ 1;
      };
      uint8_t word[correction_size];
      const Block lost= {_mm_xor_si128(half[0][1 - bit].x, half[1][1 - bit].x)};
      _mm_storeu_si128((__m128i *) word, _mm_or_si128(seed_of(lost).x, _mm_set_epi64x(0, control(0))));
      word[16]= control(1);
      for (unsigned int i= 0; i < 2; i++)
        {
          node[i].x= _mm_xor_si128(half[i][bit].x, _mm_and_si128(correction(word, bit), control_mask(node[i])));
        }
      common.append((const char *) word, correction_size);
    }
  vector<gfp> c0(width()), c1(width());
  const Block last[2]= {seed_of(node[0]), seed_of(node[1])};
  convert(c0.data(), &last[0], 1);
  convert(c1.data(), &last[1], 1);
  for (unsigned int k= 0; k < width(); k++)
    {
      gfp W= values.at(k) - c0[k] + c1[k];
      if (_mm_cvtsi128_si64(node[1].x) & 1)
        {
          W.negate();
        }
      uint8_t bytes[MAX_GFP_SZ * sizeof(mp_limb_t)];
      common.append((const char *) bytes, W.output(bytes));
    }
  items[0].common= items[1].common= common;
}

void DPF_Item::output(string &s) const
{
  s+= table.empty() ? '\0' : '\1';
  write_share(s, r);
  s+= common;
  if (table.empty())
    {
      s.append((const char *) seed, sizeof(seed));
      return;
    }
  const size_t from= s.size();
  s.resize(from + table.size() * gfp::size());
  uint8_t *at= (uint8_t *) &s[from];
  for (const gfp &x : table)
    {
      at+= x.output(at);
    }
}

void DPF_Item::input(const string &s, size_t &at, unsigned int player, unsigned int size)
{
  n= size;
  const bool is_table= *next_bytes(s, at, 1) != 0;
  r= read_share(s, at, player);
  const size_t W= n * correction_size, length= is_table ? random_id_size : W + width() * gfp::size();
  common.assign((const char *) next_bytes(s, at, length), length);
  table.resize(is_table ? ((size_t) 1 << n) * width() : 0);
  if (is_table)
    {
      const uint8_t *from= next_bytes(s, at, table.size() * gfp::size());
      for (gfp &x : table)
        {
          from+= x.input(from);
        }
      return;
    }
  gfp x;
  for (unsigned int k= 0; k < width(); k++)
    {
      x.input((const uint8_t *) common.data() + W + k * gfp::size()); // stops if it is not below p
    }
  memcpy(seed, next_bytes(s, at, sizeof(seed)), sizeof(seed));
}

void DPF_Mask::output(string &o) const
{
  write_share(o, t);
  write_share(o, s);
  o+= common;
}

void DPF_Mask::input(const string &o, size_t &at, unsigned int player)
{
  t= read_share(o, at, player);
  s= read_share(o, at, player);
  common.assign((const char *) next_bytes(o, at, random_id_size), random_id_size);
}

// Test mode (return_dpf_zero in config.h): a fixed and public key for r= 0, with 0 as its MACs
static shared_ptr<const DPF_Item> test_item(unsigned int n, unsigned int player)
{
  static thread_local map<unsigned int, shared_ptr<const DPF_Item>> made;
  shared_ptr<const DPF_Item> &item= made[n];
  if (!item)
    {
      DPF_Item items[2];
      const uint8_t seeds[2][16]= {{1}, {2}};
      vector<gfp> values(DPF_Item::width());
      values[0].assign_one();
      items[0].n= items[1].n= n;
      items[0].r= Share(0);
      items[1].r= Share(1);
      DPF_Item::make_keys(items, 0, values, seeds);
      item= make_shared<DPF_Item>(items[player]);
    }
  return item;
}

// One block from the batch. The store has erased it before it returns it
void DPF_Handles::load(unsigned int type, unsigned int n, int thread, Player &P)
{
  if (material_run.mode != Run_Mode::online)
    {
      throw runtime_error("DPF items come from a batch: run with -mode online, or build with return_dpf_zero at 1 for a test");
    }
  const string block= material_run.take_dpfs(type, n, thread);
  string common;
  for (size_t at= 0; at < block.size();)
    {
      if (type == MATERIAL_DPF)
        {
          auto item= make_shared<DPF_Item>();
          item->input(block, at, P.whoami(), n);
          common+= item->common;
          items[n].push_back(item);
        }
      else
        {
          masks.emplace_back();
          masks.back().input(block, at, P.whoami());
          common+= masks.back().common;
        }
    }
  // With different items, an opened value would tell more than x + R. Connection 2: an opening can wait on 0
  vector<string> id(2);
  id[P.whoami()]= Hash(common);
  P.Broadcast_Receive(id, false, 2);
  if (id[0] != id[1])
    {
      throw runtime_error("the two players hold different DPF items: nothing was opened with them");
    }
}

long DPF_Handles::mask(Share &R, Share &t, int reg, unsigned int n, unsigned int d, int thread, Player &P)
{
  if (P.nplayers() != 2 || Share::SD.type != Full)
    {
      throw runtime_error("DPFs are for two players with full threshold");
    }
  if (n < 1 || n > DPF_Item::max_n || d < 1 || d > 1024 || (unsigned int) numBits(gfp::pr()) < n * d + DPF_Mask::bits + 3)
    {
      throw runtime_error("MASKDPF: " + to_string(d) + " items of " + to_string(n) + " bits need 1 to 20 bits each and a prime of " +
                          to_string(n * d + DPF_Mask::bits + 3) + " bits, this one has " + to_string(numBits(gfp::pr())));
    }
  static atomic<long> made(0); // for all threads, so that a handle of another thread is unknown here
  Handle &h= handles[reg];
  h.number= (++made << 32) | reg;
  h.digits.assign(d, {nullptr, -1, {}});
  R= t= Share(P.whoami());
  if (return_dpf_zero)
    {
      for (Digit &g : h.digits)
        {
          g.item= test_item(n, P.whoami());
        }
      return h.number;
    }
  material_use.count(MATERIAL_DPF, n, d);
  material_use.count(MATERIAL_DPF_MASK, 0, 1);
  if (masks.empty())
    {
      load(MATERIAL_DPF_MASK, 0, thread, P);
    }
  deque<shared_ptr<const DPF_Item>> &from= items[n];
  for (Digit &g : h.digits)
    {
      if (from.empty())
        {
          load(MATERIAL_DPF, n, thread, P);
        }
      g.item= from.front();
      from.pop_front();
    }
  // From the highest part of R to the lowest
  t= masks.front().t;
  R.mul(masks.front().s, gfp(2));
  R.add(t);
  masks.pop_front();
  const gfp shift(1 << n);
  for (unsigned int b= d; b-- > 0;)
    {
      R.mul(R, shift);
      R.add(h.digits[b].item->r);
    }
  return h.number;
}

void DPF_Handles::evaluate(vector<gfp> &out, long handle, unsigned int digit, long place, long start, unsigned int count, const Player &P)
{
  auto h= handles.find((int) (handle & 0xFFFFFFFF));
  if (h == handles.end() || h->second.number != handle)
    {
      throw runtime_error("EVALDPF: unknown handle: MASKDPF did not make it in this thread, or its register got a newer one");
    }
  Digit &g= h->second.digits.at(digit);
  const DPF_Item &item= *g.item;
  const unsigned int size= 1U << item.n, width= DPF_Item::width();
  place&= size - 1;
  if (g.place != -1 && g.place != place)
    {
      throw runtime_error("EVALDPF: a second place for one item: never open two numbers under one mask");
    }
  if (count > size)
    {
      throw runtime_error("EVALDPF: more than all places");
    }
  // Asked again: keep all values of a small item
  if (g.place != -1 && item.table.empty() && item.n <= DPF_Item::max_table_n && g.all.empty())
    {
      g.all.resize((size_t) size * width);
      item.evaluate(g.all.data(), 0, size);
    }
  g.place= place;

  // From v= place - start down to 0, then from the highest v down
  out.resize((size_t) count * width);
  vector<gfp> up;
  unsigned int top= (place - start) & (size - 1);
  for (unsigned int done= 0; done < count;)
    {
      const unsigned int now= min(count - done, top + 1), first= top + 1 - now;
      const gfp *values= g.all.data() + (size_t) first * width;
      if (g.all.empty())
        {
          up.resize((size_t) now * width);
          item.evaluate(up.data(), first, now);
          values= up.data();
        }
      for (unsigned int i= 0; i < now; i++)
        {
          copy(values + (size_t) (now - 1 - i) * width, values + (size_t) (now - i) * width, out.begin() + (size_t) (done + i) * width);
        }
      if (return_dpf_zero && first == 0) // the test key has no MACs
        {
          for (unsigned int k= 1; k < width; k++)
            {
              out[(size_t) (done + now - 1) * width + k].add(P.get_mac_key(k - 1));
            }
        }
      done+= now;
      top= size - 1;
    }
}

// --- Offline: the two players make items in table form

// z[i]= x[i] * y[i] with triples. Opens on connection 0; the caller runs the MAC check
static vector<Share> multiply(const vector<Share> &x, const vector<Share> &y, int thread, Player &P, offline_control_data &OCD)
{
  const size_t count= x.size();
  Wait_For_Preproc(DATA_TRIPLE, count, thread, OCD);
  triples_data &T= SacrificeD[thread].TD;
  vector<Share> z(count), masked(2 * count);
  vector<gfp> opened;
  auto a= T.ta.begin(), b= T.tb.begin();
  for (size_t i= 0; i < count; i++, ++a, ++b)
    {
      masked[2 * i].sub(x[i], *a);
      masked[2 * i + 1].sub(y[i], *b);
    }
#ifdef FANNG_FAULT_INJECTION
  if (fault("wrong_dpf_opening", P.whoami()))
    {
      masked[0].set_share(0, masked[0].get_share(0) + gfp(1));
    }
#endif
  P.OP->Open_To_All_Begin(opened, masked, P, 0);
  P.OP->Open_To_All_End(opened, masked, P, 0);
  Share s;
  gfp product;
  for (size_t i= 0; i < count; i++)
    { // c + e b + d a + e d
      const gfp &e= opened[2 * i], &d= opened[2 * i + 1];
      z[i]= T.tc.front();
      s.mul(T.tb.front(), e);
      z[i].add(s);
      s.mul(T.ta.front(), d);
      z[i].add(s);
      product.mul(e, d);
      z[i].add(z[i], product, P.get_mac_keys());
      T.ta.pop_front();
      T.tb.pop_front();
      T.tc.pop_front();
    }
  return z;
}

static Share take_bit(int thread, offline_control_data &OCD)
{
  Wait_For_Preproc(DATA_BIT, 1, thread, OCD);
  list<Share> &bits= SacrificeD[thread].BD.bb;
  const Share b= bits.front();
  bits.pop_front();
  return b;
}

/* For each item n random bits and the product of every choice of them: 2^n - n - 1 triples in n - 1 rounds.
 * all[i * 2^n + v] is a share of 1 if item i hides v, else of 0
 */
static void make_tables(vector<Share> &r, vector<Share> &all, unsigned int n, unsigned int items, int thread, Player &P, offline_control_data &OCD)
{
  const Share zero(P.whoami());
  gfp one;
  one.assign_one();
  r.assign(items, zero);
  all.assign(items, zero);
  for (Share &x : all)
    {
      x.add(x, one, P.get_mac_keys());
    }
  for (unsigned int l= 0; l < n; l++)
    {
      const unsigned int size= 1U << l;
      vector<Share> x, y, bits;
      for (unsigned int i= 0; i < items; i++)
        {
          bits.push_back(take_bit(thread, OCD));
          r[i].add(r[i]);
          r[i].add(bits[i]);
          for (unsigned int v= 0; v + 1 < size; v++)
            {
              x.push_back(all[(size_t) i * size + v]);
              y.push_back(bits[i]);
            }
        }
      const vector<Share> z= x.empty() ? x : multiply(x, y, thread, P, OCD);
      vector<Share> next(2 * all.size());
      size_t at= 0;
      for (unsigned int i= 0; i < items; i++)
        {
          Share left= bits[i]; // the products of an item add up to its bit, so the last one is free
          for (unsigned int v= 0; v < size; v++)
            {
              const size_t from= (size_t) i * size + v;
              next[2 * from + 1]= v + 1 < size ? z[at++] : left;
              left.sub(left, next[2 * from + 1]);
              next[2 * from].sub(all[from], next[2 * from + 1]);
            }
        }
      all.swap(next);
    }
}

// A number that both players get for each item: it shows that they use the same items at the same time
static string common_id(const uint8_t *seed, size_t seed_size, unsigned int i)
{
  return Hash(string((const char *) seed, seed_size) + to_string(i)).substr(0, random_id_size);
}

void make_and_store_dpfs(int thread, Player &P, offline_control_data &OCD)
{
  uint8_t seed[16];
  for (const auto &d : material_run.dpfs)
    {
      const unsigned int n= d.first, at_once= 65536 >> n; // less than 100000 openings in a round
      for (unsigned int made= 0; made < d.second;)
        {
          const unsigned int items= min(at_once, d.second - made);
          vector<Share> r, all;
          make_tables(r, all, n, items, thread, P, OCD);
          Create_Random_Seed(seed, sizeof(seed), P, 0);
          P.OP->RunOpenCheck(P, "", 0); // nothing is stored before every opened value passed its MAC check
          vector<string> stored(items);
          for (unsigned int i= 0; i < items; i++)
            {
              DPF_Item item;
              item.n= n;
              item.r= r[i];
              item.common= common_id(seed, sizeof(seed), i);
              for (size_t v= (size_t) i << n; v < ((size_t) i + 1) << n; v++)
                {
                  item.table.push_back(all[v].get_share(0));
                  for (unsigned int k= 0; k < Share::SD.nmacs; k++)
                    {
                      item.table.push_back(all[v].get_mac(k));
                    }
                }
              item.output(stored[i]);
            }
          material_run.put_dpfs(MATERIAL_DPF, n, thread, stored);
          made+= items;
        }
    }
  for (unsigned int made= 0; made < material_run.dpf_masks;)
    {
      const unsigned int items= min(4096U, material_run.dpf_masks - made);
      Create_Random_Seed(seed, sizeof(seed), P, 0);
      vector<string> stored(items);
      for (unsigned int i= 0; i < items; i++)
        {
          DPF_Mask mask= {take_bit(thread, OCD), Share(P.whoami()), common_id(seed, sizeof(seed), i)};
          for (unsigned int b= 0; b < DPF_Mask::bits; b++)
            {
              mask.s.add(mask.s);
              mask.s.add(take_bit(thread, OCD));
            }
          mask.output(stored[i]);
        }
      P.OP->RunOpenCheck(P, "", 0);
      material_run.put_dpfs(MATERIAL_DPF_MASK, 0, thread, stored);
      made+= items;
    }
}
