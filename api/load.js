const { isTidbConfigured, openTidbConnection, setCors } = require("./_tidb");

module.exports = async (req, res) => {
  setCors(res);
  if (req.method === "OPTIONS") {
    return res.status(200).end();
  }
  if (req.method !== "POST" && req.method !== "GET") {
    return res.status(405).json({ success: false, message: "Method not allowed" });
  }

  if (!isTidbConfigured()) {
    return res.status(503).json({
      success: false,
      code: "TIDB_NOT_CONFIGURED",
      message: "Variabel TiDB Cloud (TIDB_URL / TIDB_HOST, TIDB_USER, TIDB_PASSWORD) belum diset di Vercel."
    });
  }

  let conn;
  try {
    conn = await openTidbConnection();

    const [matchRows] = await conn.execute(
      "SELECT match_time, total_deliveries, courier_node_id, next_order_id, courier_state, courier_speed FROM match_state WHERE id = 1"
    );
    if (!matchRows || matchRows.length === 0) {
      return res.status(200).json({
        success: false,
        message: "Belum ada data simpanan pertandingan di TiDB Cloud."
      });
    }

    const m = matchRows[0];
    const [heroRows] = await conn.execute(
      "SELECT hero_id, gold, items_received, location_node_id FROM hero_records ORDER BY hero_id ASC"
    );
    const [queueRows] = await conn.execute(
      "SELECT order_id, hero_id, hero_name, item_name, item_cost, is_priority, target_node_id, order_timestamp FROM courier_queue_save ORDER BY queue_pos ASC, order_id ASC"
    );
    const [histRows] = await conn.execute(
      "SELECT order_id, hero_name, item_name, item_cost, delivered_at, route_string, total_distance FROM delivery_history_save ORDER BY id ASC"
    );

    return res.status(200).json({
      success: true,
      backend: "tidb-cloud",
      state: {
        matchTimeSec: Number(m.match_time),
        totalDeliveries: Number(m.total_deliveries),
        nextOrderId: Number(m.next_order_id),
        courier: {
          currentNodeId: Number(m.courier_node_id),
          state: Number(m.courier_state),
          speed: Number(m.courier_speed)
        },
        heroes: heroRows.map(h => ({
          id: Number(h.hero_id),
          gold: Number(h.gold),
          itemsReceived: Number(h.items_received),
          locationNodeId: Number(h.location_node_id)
        })),
        queue: queueRows.map(q => ({
          orderId: Number(q.order_id),
          heroId: Number(q.hero_id),
          heroName: q.hero_name,
          itemName: q.item_name,
          itemCost: Number(q.item_cost),
          isPriority: Boolean(q.is_priority),
          targetNodeId: Number(q.target_node_id),
          timestamp: q.order_timestamp
        })),
        history: histRows.map(item => ({
          orderId: Number(item.order_id),
          heroName: item.hero_name,
          itemName: item.item_name,
          itemCost: Number(item.item_cost),
          deliveredAt: item.delivered_at,
          route: item.route_string,
          totalDistance: Number(item.total_distance)
        }))
      }
    });
  } catch (err) {
    console.error("TiDB load error:", err);
    return res.status(500).json({ success: false, message: "Gagal memuat dari TiDB Cloud: " + err.message });
  } finally {
    if (conn) {
      try { await conn.end(); } catch {}
    }
  }
};
