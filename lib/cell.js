const { put, head, BlobNotFoundError } = require('@vercel/blob');
// One small value in Blob storage. It is kept in the file's content type because head() always
// returns the latest one, while reading the file itself can return a cached older copy.
// Reading is a "simple" operation (10,000 free a month); writing is an "advanced" one (2,000).
const ENV = process.env.VERCEL_ENV === 'production' ? '' : 'preview-';
const file = (name) => `cells/${ENV}${name}.txt`;
const TYPE = 'text/plain; v=';

const read = async (name) => {
  try {
    const b = await head(file(name));
    return { value: b.contentType.startsWith(TYPE) ? b.contentType.slice(TYPE.length) : '', etag: b.etag, url: b.url };
  } catch (e) {
    if (e instanceof BlobNotFoundError) return null;
    throw e;
  }
};
// With an etag, the write fails if someone else wrote first. With etag null, it fails if the
// value already exists. Without one, it always writes.
const write = (name, value, etag) => put(file(name), value, {
  access: 'public', addRandomSuffix: false, contentType: TYPE + value, cacheControlMaxAge: 60,
  ...(etag === null ? {} : etag ? { ifMatch: etag, allowOverwrite: true } : { allowOverwrite: true }),
});
module.exports = { read, write };
