#include "Queue.h"

void initCourierQueue(CourierQueue& q) {
    q.front = nullptr;
    q.rear = nullptr;
    q.count = 0;
}

bool isCourierQueueEmpty(const CourierQueue& q) {
    return q.front == nullptr;
}

void enqueueDelivery(CourierQueue& q, const DeliveryOrder& order) {
    DeliveryQueueNode* newNode = new DeliveryQueueNode;
    newNode->data = order;
    newNode->next = nullptr;

    if (isCourierQueueEmpty(q)) {
        q.front = newNode;
        q.rear = newNode;
    } else {
        q.rear->next = newNode;
        q.rear = newNode;
    }
    q.count++;
}

void enqueuePriorityDelivery(CourierQueue& q, const DeliveryOrder& order) {
    DeliveryQueueNode* newNode = new DeliveryQueueNode;
    newNode->data = order;
    newNode->next = nullptr;

    if (isCourierQueueEmpty(q)) {
        q.front = newNode;
        q.rear = newNode;
    } else if (order.isPriority && !q.front->data.isPriority) {
        newNode->next = q.front;
        q.front = newNode;
    } else {
        DeliveryQueueNode* curr = q.front;
        while (curr->next != nullptr && curr->next->data.isPriority) {
            curr = curr->next;
        }
        newNode->next = curr->next;
        curr->next = newNode;
        if (newNode->next == nullptr) {
            q.rear = newNode;
        }
    }
    q.count++;
}

bool dequeueDelivery(CourierQueue& q, DeliveryOrder& outOrder) {
    if (isCourierQueueEmpty(q)) {
        return false;
    }

    DeliveryQueueNode* temp = q.front;
    outOrder = temp->data;

    q.front = q.front->next;
    if (q.front == nullptr) {
        q.rear = nullptr;
    }

    delete temp;
    q.count--;
    return true;
}

bool peekCourierQueue(const CourierQueue& q, DeliveryOrder& outOrder) {
    if (isCourierQueueEmpty(q)) {
        return false;
    }
    outOrder = q.front->data;
    return true;
}

// Membatalkan pesanan berdasarkan orderId di mana saja di dalam Queue
bool cancelDeliveryOrder(CourierQueue& q, int orderId, DeliveryOrder& outCancelled) {
    if (isCourierQueueEmpty(q)) {
        return false;
    }

    // Jika yang dibatalkan adalah elemen terdepan (front)
    if (q.front->data.orderId == orderId) {
        return dequeueDelivery(q, outCancelled);
    }

    // Cari node di tengah atau belakang
    DeliveryQueueNode* prev = q.front;
    DeliveryQueueNode* curr = q.front->next;

    while (curr != nullptr) {
        if (curr->data.orderId == orderId) {
            outCancelled = curr->data;
            prev->next = curr->next;
            if (curr == q.rear) {
                q.rear = prev;
            }
            delete curr;
            q.count--;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }

    return false; // Tidak ditemukan
}

int getCourierQueueCount(const CourierQueue& q) {
    return q.count;
}

void clearCourierQueue(CourierQueue& q) {
    DeliveryOrder dummy;
    while (!isCourierQueueEmpty(q)) {
        dequeueDelivery(q, dummy);
    }
}
