// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
// C++ counterpart to BSwap.c, settings are supplied as the last selected file.
inline Parts route(Parts in, int block, bool combine) {
  need(in.size() >= 2 && in.last().size() <= 65536 && block >= 0);
  auto tokens = in.takeLast().simplified().split(' ');
  auto number = [](const B &word) {
    bool ok = false;
    int v = word.toInt(&ok);
    need(ok && v >= 0 && v <= 1024);
    return v;
  };
  int period = number(tokens.first());
  need(period > 0 && tokens.size() == 1 + period * 2);
  struct Route {
    int src, dst, lane;
  };
  QList<Route> map;
  QSet<int> used;
  QVector<int> counts(period, 0);
  int lanes = 0;
  for (int i = 0; i < period; i++) {
    int src = number(tokens[2 * i + 1]), dst = number(tokens[2 * i + 2]);
    need(src < period && dst < period && !used.contains(src));
    used.insert(src);
    map.append(Route{src, dst, counts[dst]++});
    lanes = qMax(lanes, dst + 1);
  }
  need(in.size() == (combine ? lanes : 1));
  auto bytes = [&](int units) -> qint64 {
    need(units > 0 && (block || units % 8 == 0));
    return block ? qint64(units) * block : units / 8;
  };
  qint64 size = 0;
  for (auto &x : in)
    size += x.size();
  need(size && size % bytes(period) == 0 && size <= 512 * MB);
  qint64 cycles = size / bytes(period);
  Parts out;
  if (combine)
    out << B(size, 0);
  for (int j = 0; j < lanes; j++) {
    auto n = cycles * bytes(counts[j]);
    if (combine)
      need(in[j].size() == n);
    else
      out << B(n, 0);
  }
  auto single = combine ? out[0].data() : in[0].data();
  for (auto r : map) {
    auto multi = combine ? in[r.dst].data() : out[r.dst].data();
    for (qint64 k = 0; k < cycles; k++) {
      qint64 a = k * period + r.src, b = k * counts[r.dst] + r.lane;
      auto from = single, to = multi;
      if (combine) {
        std::swap(a, b);
        std::swap(from, to);
      }
      if (block)
        memcpy(to + b * block, from + a * block, block);
      else
        to[b / 8] |= ((uchar(from[a / 8]) >> (7 - a % 8)) & 1) << (7 - b % 8);
    }
  }
  return out;
}
