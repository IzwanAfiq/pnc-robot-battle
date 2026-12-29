const { read, write } = require('../lib/cell');
// Visitor counter. The page sends one POST per browser per day, and GET only reads the total.
// Nothing about the visitor is stored.

// The free Blob plan locks the whole store, including everything in it, after 2,000
// writes in a month. So after 10 writes in a day, only 1 visit in 10 is written and counts as 10,
// and after 20 only 1 in 100, counting as 100. The total stays right on average.
const step = (writes) => (writes < 10 ? 1 : writes < 20 ? 10 : 100);
const today = () => new Date(Date.now() + 8 * 3600e3).toISOString().slice(0, 10).replace(/-/g, '');
const parse = (c) => {
  const [total, day, writes] = String(c?.value || '').split('.').map(Number);
  return { total: total || 0, writes: day === Number(today()) ? writes || 0 : 0 };
};
const wait = (ms) => new Promise((r) => setTimeout(r, ms));

const add = async () => {
  for (let n = 0; ; n++) {
    const c = await read('visits');
    const { total, writes } = parse(c);
    const by = step(writes);
    if (n === 0 && Math.random() * by >= 1) return total;
    try {
      await write('visits', `${total + by}.${today()}.${writes + 1}`, c ? c.etag : null);
      return total + by;
    } catch (e) {
      // Another visitor was counted at the same moment: read again and retry.
      if (n >= 4) throw e;
      await wait(50 + Math.random() * 200 * (n + 1));
    }
  }
};

module.exports = async (req, res) => {
  res.setHeader('Cache-Control', 'no-store');
  try {
    if (req.method === 'POST') return res.status(200).json({ total: await add() });
    if (req.method !== 'GET') return res.status(405).json({ error: 'Not allowed' });
    const { total } = parse(await read('visits'));
    res.setHeader('Vercel-CDN-Cache-Control', 'max-age=60');
    return res.status(200).json({ total });
  } catch (e) {
    console.error(e);
    return res.status(500).json({ error: 'Server error' });
  }
};
