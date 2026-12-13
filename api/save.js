const { isTidbConfigured, openTidbConnection, setCors } = require("./_tidb");

module.exports = async (req, res) => {
  setCors(res);
  if (req.method === "OPTIONS") {
    return res.status(200).end();
  }
  if (req.method !== "POST") {
    return res.status(405).json({ success: false, message: "Method not allowed" });
  }

  if (!isTidbConfigured()) {
    return res.status(503).json({
      success: false,
      code: "TIDB_NOT_CONFIGURED",
      message: "Variabel TiDB Cloud (TIDB_URL / TIDB_HOST, TIDB_USER, TIDB_PASSWORD) belum diset di Vercel."
    });
  }

  let body = req.body;
  if (typeof body === "string") {
    try {
      body = JSON.parse(body);
    } catch {
      return res.status(400).json({ success: false, message: "Invalid JSON body" });
    }
  }

  if (!body || typeof body !== "object" || !body.courier || !Array.isArray(body.heroes)) {
    return res.status(400).json({ success: false, message: "Payload state tidak lengkap." });
  }

  let conn;
  try {
    conn = await openTidbConnection();
    await conn.beginTransaction();

    const matchTimeSec = Number(body.matchTimeSec ?? 180);
    const totalDeliveries = Number(body.totalDeliveries ?? 0);
    const nextOrderId = Number(body.nextOrderId ?? 501);
    const courierNodeId = Number(body.courier.currentNodeId ?? 1);
    const courierState = Number(body.courier.state ?? 0);
    const courierSpeed = Number(body.courier.speed ?? 380);

    await conn.execute(
      `INSERT INTO match_state (id, match_time, total_deliveries, courier_node_id, next_order_id, courier_state, courier_speed)
       VALUES (1, ?, ?, ?, ?, ?, ?)
       ON DUPLICATE KEY UPDATE
         match_time = VALUES(match_time),
         total_deliveries = VALUES(total_deliveries),
         courier_node_id = VALUES(courier_node_id),
         next_order_id = VALUES(next_order_id),
         courier_state = VALUES(courier_state),
         courier_speed = VALUES(courier_speed)`,
      [matchTimeSec, totalDeliveries, courierNodeId, nextOrderId, courierState, courierSpeed]
    );

    for (const h of body.heroes) {
      await conn.execute(
        `INSERT INTO hero_records (hero_id, gold, items_received, location_node_id)
         VALUES (?, ?, ?, ?)
         ON DUPLICATE KEY UPDATE
           gold = VALUES(gold),
           items_received = VALUES(items_received),
           location_node_id = VALUES(location_node_id)`,
        [Number(h.id), Number(h.gold), Number(h.itemsReceived), Number(h.locationNodeId)]
      );
    }

    await conn.execute("DELETE FROM courier_queue_save");
    const queue = Array.isArray(body.queue) ? body.queue : [];
    for (let i = 0; i < queue.length; i++) {
      const q = queue[i];
      await conn.execute(
        `INSERT INTO courier_queue_save
         (order_id, hero_id, hero_name, item_name, item_cost, is_priority, target_node_id, order_timestamp, queue_pos)
         VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)`,
        [
          Number(q.orderId),
          Number(q.heroId),
          String(q.heroName || ""),
          String(q.itemName || ""),
          Number(q.itemCost ?? 0),
          q.isPriority ? 1 : 0,
          Number(q.targetNodeId ?? 1),
          String(q.timestamp || ""),
          i
        ]
      );
    }

    await conn.execute("DELETE FROM delivery_history_save");
    // body.history disusun terbaru-ke-terlama; balik agar id ASC menyimpan urutan kronologis
    const historyChrono = Array.isArray(body.history) ? [...body.history].reverse() : [];
    for (const item of historyChrono) {
      await conn.execute(
        `INSERT INTO delivery_history_save
         (order_id, hero_name, item_name, item_cost, delivered_at, route_string, total_distance)
         VALUES (?, ?, ?, ?, ?, ?, ?)`,
        [
          Number(item.orderId),
          String(item.heroName || ""),
          String(item.itemName || ""),
          Number(item.itemCost ?? 0),
          String(item.deliveredAt || ""),
          String(item.route || ""),
          Number(item.totalDistance ?? 0)
        ]
      );
    }

    await conn.commit();
    return res.status(200).json({ success: true, backend: "tidb-cloud" });
  } catch (err) {
    if (conn) {
      try { await conn.rollback(); } catch {}
    }
    console.error("TiDB save error:", err);
    return res.status(500).json({ success: false, message: "Gagal menyimpan ke TiDB Cloud: " + err.message });
  } finally {
    if (conn) {
      try { await conn.end(); } catch {}
    }
  }
};
