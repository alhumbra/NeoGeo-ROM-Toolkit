// NRT 0.7.4, 2026-12-20. Input validation and output safety review.
// NRT 0.7.3 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include <QtCore>
#include <zlib.h>
using B = QByteArray;
using Parts = QList<B>;
constexpr int MB = 1048576;
B cryptRom(B, int, char, bool, const char *);
#define need(yes) requireInput((yes), __FILE__, __LINE__)
inline void requireInput(bool yes, const char *file, int line) {
  if (!yes)
    throw QString("%1:%2").arg(file).arg(line);
}
inline QString crc(const B &b) {
  return QString::number(crc32(0, (const Bytef *)b.constData(), b.size()), 16)
      .rightJustified(8, '0');
}
inline QString sha(const B &b) {
  return QCryptographicHash::hash(b, QCryptographicHash::Sha1).toHex();
}
B swap16(B b) {
  need(b.size() % 2 == 0);
  auto p = b.data();
  for (int i = 0; i < b.size(); i += 2)
    std::swap(p[i], p[i + 1]);
  return b;
}
// Neo_cmc_xordata.py by Shigeshigeru. Deterministic blank slots, no forced
// overwrite.
B m1(B b, B want, bool write) {
  need(b.size() >= 65536 && want.size() == 4);
  auto p = (uchar *)b.data();
  auto t = p + 0xf9a0;
  int bits[] = {22, 30, 16, 26, 12, 14, 18, 20},
      xr[] = {10, 28, 4, 24, 0, 6, 2, 8};
  int pos = 0xf800, fill = t[0];
  B got(4, 0);
  if (write)
    for (int i = 0; i < 32; i++)
      need(t[i] == fill);
  for (int i = 0; i < 8; i++) {
    auto a = t + bits[i], x = t + xr[i];
    if (write) {
      while (pos < 0xfc00 &&
             ((pos >= 0xf9a0 && pos < 0xf9c0) || p[pos] != fill))
        pos++;
      need(pos < 0xfc00);
      p[pos] = (i % 2) ? 0 : want[i / 2];
      int r = (pos >> 1) | ((pos & 1) << 15);
      pos++;
      qToLittleEndian<quint16>(0, a);
      qToBigEndian<quint16>(r, x);
    }
    int r = qFromLittleEndian<quint16>(a) ^ qFromBigEndian<quint16>(x);
    got[i / 2] = char(got[i / 2] ^ p[quint16((r << 1) | (r >> 15))]);
  }
  if (write) {
    need(got == want);
    return b;
  }
  return got;
}
B join(Parts a, int w) {
  if (w == 0)
    return a.join("");
  need(a.size() % 2 == 0 && w > 0);
  B out;
  for (int k = 0; k < a.size(); k += 2) {
    int n = a[k].size();
    need(n == a[k + 1].size() && n % w == 0);
    B b(2 * n, 0);
    auto p = b.data();
    for (int i = 0; i < n; i += w)
      for (int j = 0; j < 2; j++)
        memcpy(p + 2 * i + j * w, a[k + j].constData() + i, w);
    out += b;
  }
  return out;
}
Parts split(const B &b, int n, int w = 0) {
  // Bound the number of allocations and output files before splitting.
  need(!b.isEmpty() && b.size() <= 512 * MB && n > 0 && w >= 0 &&
       b.size() % n == 0 && b.size() / n <= 4096 && (!w || n % w == 0));
  Parts a;
  if (!w) {
    for (int i = 0; i < b.size(); i += n)
      a << b.mid(i, n);
    return a;
  }
  need(b.size() % (2 * n) == 0);
  for (int k = 0; k < b.size(); k += 2 * n)
    for (int j = 0; j < 2; j++) {
      B x(n, 0);
      auto p = x.data();
      for (int i = 0; i < n; i += w)
        memcpy(p + i, b.constData() + k + 2 * i + j * w, w);
      a << x;
    }
  return a;
}
B packP(Parts a) {
  need(a.size() == 3 && a[0].size() == 4 * MB && a[1].size() == 4 * MB &&
       a[2].size() == MB);
  auto tail = a.takeLast();
  return join(a, 2) + tail;
}
Parts unpackP(B b) {
  need(b.size() == 9 * MB);
  return split(b.left(8 * MB), 4 * MB, 2) << b.right(MB);
}
// MAME neopcb.cpp svcpcb_gfx_decrypt and inverse, incl. fixed layer
template <int N>
quint32 perm(quint32 v, const int (&order)[N], bool inv = false) {
  quint32 result = 0;
  for (int j = 0; j < N; j++) {
    int a = order[j], b = N - 1 - j;
    if (inv)
      std::swap(a, b);
    result |= ((v >> a) & 1u) << b;
  }
  return result;
}
B board(B b, int id, bool toPCB) {
  need((id == 268 || id == 269) && b.size() == 64 * MB);
  const int addr[] = {4, 11, 14, 8, 12, 16, 0,  10, 19, 3, 6,
                      2, 7,  13, 1, 17, 9,  20, 15, 18, 5};
  const int data[] = {9,  13, 19, 0,  23, 15, 3,  5,  4,  12, 17,
                      30, 18, 21, 11, 6,  27, 10, 26, 28, 20, 2,
                      14, 29, 24, 8,  1,  16, 25, 31, 7,  22};
  const int fix[] = {4, 0, 7, 2, 5, 1, 6, 3};
  auto transform = [&] {
    B out(b.size(), 0);
    auto p = out.data();
    auto src = b.constData();
    for (int i = 0; i < b.size() / 4; i++) {
      int j = (i & ~0x1fffff) | (perm(i, addr) ^ 0xc8923);
      auto v = qFromLittleEndian<quint32>(src + 4 * (toPCB ? i : j));
      qToLittleEndian<quint32>(toPCB ? perm(v, data, true) ^ 0xe9c42134u
                                     : perm(v ^ 0xe9c42134u, data),
                               p + 4 * (toPCB ? j : i));
    }
    b = out;
  };
  if (!toPCB)
    transform();
  b = cryptRom(b, id, 'C', false, "");
  int n = id == 268 ? 131072 : 524288;
  auto p = (uchar *)b.data() + b.size() - n;
  for (int i = 0; i < n; i++)
    p[i] = toPCB ? (perm(p[i], fix, true) ^ 0xd2) : perm(p[i] ^ 0xd2, fix);
  b = cryptRom(b, id, 'C', true, "");
  if (toPCB)
    transform();
  return b;
}
#include "bswap.h"
inline bool smaProgram(int id) {
  return id == 251 || id == 253 || id == 256 || id == 257;
}
struct Job {
  int id, op, n, offset;
  char type;
  B sub, key;
  Parts run(Parts a) const {
    need(!a.empty());
    B b = a[0];
    int count = a.size();
    auto cv = [&](B x, bool e) {
      return cryptRom(x, id, type, e, sub.constData());
    };
    switch (op) {
    case 0:
    case 1: {
      bool enc = op == 0;
      if (type == 'C') {
        int expected =
            (id == 70 || id == 252 || id == 259 || id == 260 || id == 267) ? 16
            : id == 261                                                    ? 32
            : (id == 255 || id == 263)                                     ? 48
                                                                           : 64;
        qint64 total = 0;
        for (auto &part : a)
          total += part.size();
        need(total == expected * MB);
      }
      if (type == 'M')
        need(key.size() == 4 && key[2] == 0x2b);
      if (type == 'P' && smaProgram(id) && count > 1) {
        // The SMA bank precedes the program even when its filename sorts last.
        int bank = -1;
        for (int i = 0; i < count; ++i)
          if (a[i].size() == MB / 4) {
            need(bank < 0);
            bank = i;
          }
        if (bank >= 0)
          a.move(bank, 0);
        int start = bank >= 0 ? 1 : 0;
        int chips = count - start;
        need(chips == 2 || chips == 4);
        for (int i = start; i < count; ++i)
          need(a[i].size() == 8 * MB / chips);
      }
      if (count > 1) {
        if (type == 'C')
          b = join(a, 1);
        else if (type == 'P' && id == 271)
          b = packP(a);
        else if (type == 'P' && (id == 268 || id == 269))
          b = join(a, 2);
        else if (type == 'V' || type == 'P')
          b = join(a, 0);
        else
          throw 1;
      }
      if (type == 'P' && smaProgram(id)) {
        if (b.size() == 8 * MB)
          b.prepend(B(MB, 0));
        else if (b.size() == 8 * MB + MB / 4)
          b.prepend(B(3 * MB / 4, 0));
      }
      return {cv(b, enc)};
    }
    case 2:
      need(count == 1 && n > 0 && n <= b.size());
      return {cryptRom(b.right(n), id, 'S', false, "")};
    case 3:
      need(count == 2 && a[1].size() <= b.size());
      return {b.left(b.size() - a[1].size()) +
              cryptRom(a[1], id, 'S', true, "")};
    case 4:
      need(count == 1);
      return {m1(b, key, false)};
    case 5:
      need(count == 1 && (id == 251 || id == 254 || id == 255));
      return {m1(b, key, true)};
    case 6:
      return {packP(a)};
    case 7:
      need(count == 1);
      return unpackP(b);
    case 8:
      need(count == 1);
      return {swap16(b)};
    case 9:
      need(count == 1 && offset >= 0 && n > 0 &&
           qint64(offset) + n <= b.size());
      return {b.mid(offset, n)};
    case 10:
      return {join(a, 0)};
    case 11:
      need(count == 1);
      return split(b, n);
    case 12:
    case 13:
      if (op == 12)
        need(id == 269);
      need(count == 1 || count == 8);
      return split(board(count == 1 ? b : join(a, 1), id, true),
                   op == 12 ? 32 * MB : 16 * MB, op == 12 ? 0 : 2);
    case 14:
      if (id == 268)
        need(count == 4);
      need(count == 2 || count == 4);
      return split(board(join(a, count == 2 ? 0 : 2), id, false), 8 * MB, 1);
    case 15:
      need(count == 2 && b.size() == 32 * MB && a[1].size() == 32 * MB);
      return split(join(a, 0), 16 * MB, 2);
    case 16:
      need(count == 4 && join(a, 0).size() == 64 * MB);
      return split(join(a, 2), 32 * MB);
    case 17:
    case 18:
      return {join(a, op - 16)};
    case 19:
    case 20:
      need(count == 1);
      return split(b, n, op - 18);
    case 33: // high and low nibble, one value per byte in each file
      need(count == 1 && b.size() <= 256 * MB && !b.isEmpty());
      {
        B hi(b.size(), 0), lo(b.size(), 0);
        for (qsizetype i = 0; i < b.size(); ++i) {
          hi[i] = uchar(b.at(i)) >> 4;
          lo[i] = uchar(b.at(i)) & 15;
        }
        return {hi, lo};
      }
    case 34:
      need(count == 2 && !b.isEmpty() && b.size() == a[1].size());
      for (qsizetype i = 0; i < b.size(); ++i) {
        unsigned high = uchar(b.at(i)), low = uchar(a[1].at(i));
        need(high < 16 && low < 16);
        b[i] = char((high << 4) | low);
      }
      return {b};
    case 35:
      need(count == 1 && !b.isEmpty());
      for (auto &v : b) {
        unsigned u = uchar(v);
        v = char((u >> 4) | ((u & 15) << 4));
      }
      return {b};
    case 22:
    case 23:
      return route(a, n, op == 23);
    case 21:
      need(count == 2 && offset >= 0 && offset + a[1].size() <= b.size());
      b.replace(offset, a[1].size(), a[1]);
      return {b};
    default:
      throw 1;
    }
  }
};
