const { isTidbConfigured, setCors } = require("./_tidb");

module.exports = async (req, res) => {
  setCors(res);
  if (req.method === "OPTIONS") {
    return res.status(200).end();
  }

  return res.status(200).json({
    ok: true,
    runtime: "vercel-tidb",
    tidbConfigured: isTidbConfigured()
  });
};
