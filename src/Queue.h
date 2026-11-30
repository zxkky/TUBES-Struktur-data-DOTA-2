#ifndef DOTA_QUEUE_H
#define DOTA_QUEUE_H

#include <string>

// Struktur Data Permintaan Pengiriman Item oleh Hero
struct DeliveryOrder {
    int orderId;
    int heroId;
    std::string heroName;       // Contoh: "Shadow Fiend", "Anti-Mage", "Invoker"
    std::string itemName;       // Contoh: "Bottle", "Power Treads", "Black King Bar"
    int itemCost;               // Harga gold item
    int heroLocationNodeId;     // Node lokasi hero di peta Graph saat ini
    bool isPriority;            // True jika item krusial/darurat (Bottle/Healing Salve/Wards)
    std::string timestamp;      // Waktu pemesanan (format MM:SS)
};

// Node untuk Singly Linked List Queue
struct DeliveryQueueNode {
    DeliveryOrder data;
    DeliveryQueueNode* next;
};

// ADT Manual Queue untuk Antrean Pengiriman Kurir
struct CourierQueue {
    DeliveryQueueNode* front;
    DeliveryQueueNode* rear;
    int count;
};

// Operasi Primitif Queue
void initCourierQueue(CourierQueue& q);
bool isCourierQueueEmpty(const CourierQueue& q);
void enqueueDelivery(CourierQueue& q, const DeliveryOrder& order);
void enqueuePriorityDelivery(CourierQueue& q, const DeliveryOrder& order); // Priority triage
bool dequeueDelivery(CourierQueue& q, DeliveryOrder& outOrder);
bool peekCourierQueue(const CourierQueue& q, DeliveryOrder& outOrder);

// Fitur Wajib: Membatalkan Pesanan dari dalam Antrean
bool cancelDeliveryOrder(CourierQueue& q, int orderId, DeliveryOrder& outCancelled);

int getCourierQueueCount(const CourierQueue& q);
void clearCourierQueue(CourierQueue& q);

#endif // DOTA_QUEUE_H
