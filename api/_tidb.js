const mysql = require("mysql2/promise");

function isTidbConfigured() {
  if (process.env.TIDB_URL && process.env.TIDB_URL.trim() !== "") {
    return true;
  }
  return Boolean(
    process.env.TIDB_HOST &&
    process.env.TIDB_USER &&
    process.env.TIDB_PASSWORD
  );
}

function getConnectionConfig() {
  const ssl = {
    minVersion: "TLSv1.2",
    rejectUnauthorized: process.env.TIDB_SSL_REJECT_UNAUTHORIZED !== "false"
  };

  if (process.env.TIDB_URL && process.env.TIDB_URL.trim() !== "") {
    const parsed = new URL(process.env.TIDB_URL.trim());
    return {
      host: parsed.hostname,
      port: Number(parsed.port || 4000),
      user: decodeURIComponent(parsed.username),
      password: decodeURIComponent(parsed.password),
      database: parsed.pathname ? parsed.pathname.replace(/^\//, "") || "test" : "test",
      ssl
    };
  }

  return {
    host: process.env.TIDB_HOST,
    port: Number(process.env.TIDB_PORT || 4000),
    user: process.env.TIDB_USER,
    password: process.env.TIDB_PASSWORD,
    database: process.env.TIDB_DATABASE || "test",
    ssl
  };
}

async function openTidbConnection() {
  const cfg = getConnectionConfig();
  const conn = await mysql.createConnection(cfg);
  await ensureTables(conn);
  return conn;
}

async function ensureTables(conn) {
  await conn.query(`
    CREATE TABLE IF NOT EXISTS match_state (
      id INT PRIMARY KEY,
      match_time INT NOT NULL,
      total_deliveries INT NOT NULL,
      courier_node_id INT NOT NULL,
      next_order_id INT NOT NULL DEFAULT 501,
      courier_state INT NOT NULL DEFAULT 0,
      courier_speed INT NOT NULL DEFAULT 380
    )
  `);

  await conn.query(`
    CREATE TABLE IF NOT EXISTS hero_records (
      hero_id INT PRIMARY KEY,
      gold INT NOT NULL,
      items_received INT NOT NULL,
      location_node_id INT NOT NULL DEFAULT 1
    )
  `);

  await conn.query(`
    CREATE TABLE IF NOT EXISTS courier_queue_save (
      order_id INT PRIMARY KEY,
      hero_id INT NOT NULL,
      hero_name VARCHAR(120) NOT NULL,
      item_name VARCHAR(120) NOT NULL,
      item_cost INT NOT NULL,
      is_priority TINYINT(1) NOT NULL,
      target_node_id INT NOT NULL,
      order_timestamp VARCHAR(20) NOT NULL,
      queue_pos INT NOT NULL
    )
  `);

  await conn.query(`
    CREATE TABLE IF NOT EXISTS delivery_history_save (
      id INT AUTO_INCREMENT PRIMARY KEY,
      order_id INT NOT NULL,
      hero_name VARCHAR(120) NOT NULL,
      item_name VARCHAR(120) NOT NULL,
      item_cost INT NOT NULL,
      delivered_at VARCHAR(20) NOT NULL,
      route_string TEXT NOT NULL,
      total_distance INT NOT NULL
    )
  `);
}

function setCors(res) {
  res.setHeader("Access-Control-Allow-Origin", "*");
  res.setHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  res.setHeader("Access-Control-Allow-Headers", "Content-Type");
}

module.exports = {
  isTidbConfigured,
  openTidbConnection,
  setCors
};
