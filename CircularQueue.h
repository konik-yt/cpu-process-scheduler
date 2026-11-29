#pragma once
#include <iostream>
using namespace std;
template <typename T>
class QNode{
    public:
    T val;
    QNode<T>* next;
    QNode(T v){
        val = v;
        next = NULL;
    }
};
template <typename T>
class CircularQueue{
    QNode<T>* tail;
    int size;
    public:
    CircularQueue(){
        tail = NULL;
        size = 0;
    }
    ~CircularQueue(){
        T tmp = T();
        while(dequeue(tmp)){}
    }
    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;
    bool isEmpty(){
        return size == 0;
    }
    int getSize(){
        return size;
    }
    void enque(T x){
        QNode<T>* q = new QNode<T>(x);
        if(tail == NULL){
            tail = q;
            q->next = q;
        }else{
            q->next = tail->next;
            tail->next = q;
            tail = q;
        }
        size++;
    }
    bool dequeue(T &out){
        if(isEmpty()){
            return false;
        }
        QNode<T>* q = tail->next;
        out = q->val;
        if(q == tail){
            tail = NULL;
        }else{
            tail->next = q->next;
        }
        delete q;
        size--;
        return true;
    }
    bool peek(T &out){
        if(isEmpty()){
            return false;
        }
        out = tail->next->val;
        return true;
    }
    void rotate(){
        if(!isEmpty()){
            tail = tail->next;
        }
    }
    void display(){
        cout<<"[";
        if(!isEmpty()){
            QNode<T>* q = tail->next;
            for(int i=0;i<size;i++){
                cout<<q->val<<" ";
                q = q->next;
            }
        }
        cout<<"]";
    }
    void displayPid(){
        cout<<"[";
        if(!isEmpty()){
            QNode<T>* q = tail->next;
            for(int i=0;i<size;i++){
                cout<<"P"<<q->val->pid<<" ";
                q = q->next;
            }
        }
        cout<<"]";
    }
};
