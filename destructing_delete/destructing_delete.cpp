#include <deque>
#include <assert.h>
#include <iostream>
#include <memory>
#include <string>

class TGlobalObjectsPool;

class TGlobalSavedObject {
    friend class TGlobalObjectsPool;
    int GlobalObjectCounter /* set by allocator */;
public:
    std::string x;
    std::string y;
    TGlobalSavedObject() {}

    
    static void* operator new(std::size_t count);

#ifndef DESTRUCTING
    static void operator delete(void* ptr, std::size_t count);
#else
    static void operator delete(TGlobalSavedObject* ptr, std::destroying_delete_t );
#endif

    void PrintSelf() {
        std::cout << "my pool address is " << GlobalObjectCounter << "| " << x << std::endl;
    }
};



struct TGlobalObjectsPool {
    std::deque<int[(sizeof(TGlobalSavedObject) + sizeof(int) - 1)/sizeof(int)]> Slots;
    std::deque<int> NonUsedSlots;
} GlobalStorage;



void* TGlobalSavedObject::operator new(std::size_t count) {
    assert(count == 1);
    if (GlobalStorage.NonUsedSlots.empty()) {
        GlobalStorage.NonUsedSlots.push_back(GlobalStorage.Slots.size());
        GlobalStorage.Slots.emplace_back();
    }
    auto& dst = GlobalStorage.Slots[GlobalStorage.NonUsedSlots.back()];
    reinterpret_cast<TGlobalSavedObject&>(dst).GlobalObjectCounter = GlobalStorage.NonUsedSlots.back();
    GlobalStorage.NonUsedSlots.pop_back();

    return &dst;
}


#ifndef DESTRUCTING
void TGlobalSavedObject::operator delete(void* ptr, std::size_t count) {
    auto& slot = *reinterpret_cast<TGlobalSavedObject*>(ptr);
    std::cout << "deleting with pool address " << slot.GlobalObjectCounter << /*" name was " << slot.x* << */ std::endl;
    GlobalStorage.NonUsedSlots.push_back(slot.GlobalObjectCounter);
}
#else
void TGlobalSavedObject::operator delete(TGlobalSavedObject* slot, std::destroying_delete_t ) {
    std::cout << "deleting with pool address " << slot->GlobalObjectCounter << " name was " << slot->x << std::endl;
    GlobalStorage.NonUsedSlots.push_back(slot->GlobalObjectCounter);
    #ifdef DODESTRUCT
    slot->~TGlobalSavedObject();
    #endif
}
#endif

void usingFunction() {
    {
        std::unique_ptr<TGlobalSavedObject> ptr1 {new TGlobalSavedObject};
        ptr1->x = "fdsafdsafdsa afdsfdsafdsa fdsafdsafds";
        std::unique_ptr<TGlobalSavedObject> ptr2 {new TGlobalSavedObject};
        ptr1->PrintSelf();
        ptr2->PrintSelf();
    }
    {
        std::unique_ptr<TGlobalSavedObject> ptr3 {new TGlobalSavedObject};
        ptr3->x = "abcdefabcdefabcdefabcdefabcdefabcdef";
        ptr3->PrintSelf();
        
        TGlobalSavedObject* ptr4 = new TGlobalSavedObject;
        ptr4->PrintSelf();
        delete ptr4;
    }
}

int main() {
    usingFunction();
    return 0;
}
