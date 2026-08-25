
Вот есть operator new/delete - и их поддержка в языке это прямо что-то широкое и развесистое. Когда глядишь на это становится интересно: то ли в прошлом люди по другому представляли основные паттерны программирования и что является "рутиной, которую надо оптимизировать"; то ли есть области, сильно далёкие от моей лакуны, где это и правда часть рутины.
Часто надо переопределять "создание объекта на куче где-то"? Если уж хочется создать по особенному - как будто нужен контекст, контейнер/мемори-провайдер или ещё что-то, через что мы это будем делать.

Задумался я об этом потому, что коллега рассказал об одном нововведении 20-ых плюсов, как раз в районе operator delete - std::destroying_delete_t, ниже воспроизвёл ситуацию, где оно бывает нужно.

Представим, что мы переопределили аллокацию в куче у объекта, например через создание в контейнере синглтона.

```
class TGlobalSavedObject {
    friend class TGlobalObjectsPool;
    int GlobalObjectCounter /* set by allocator */;
public:
    TGlobalSavedObject() {}

    static void operator delete(void* ptr, std::size_t count);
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
void TGlobalSavedObject::operator delete(void* ptr, std::size_t count) {
    auto& slot = *reinterpret_cast<TGlobalSavedObject*>(ptr);
    GlobalStorage.NonUsedSlots.push_back(slot.GlobalObjectCounter);
}

```

Ничего хитрого: append-only + список пустых слотов. Кмк обычно для хранения данных аллокатора используют всё таки не внутренние поля класса, а либо ручные смещения, либо уж через наследования доп итемы объявим, но предположим что мы написали ровно так.

И данный код под msan ругается на использование неинициализированной памяти. Дело в том, что компилятор вызывает деструктор до вызова operator delete, конкретно msan ещё и помечает зоны объекта как неинициализированные, поэтому замечает обращение к GlobalObjectCounter внутри переопределённого `operator delete`. Замечу, что если бы тип был не простым, то у нас бы тоже мало что вышло - ведь вызов конструктора после new бы перезатирал объект, если бы он был сложным.

Так вот - получается что мы хотим вызвать деструктор где-то внутрях `operator delete`. Ровно для этой задачи можно объявить специальную версию оператора `static void operator delete(TGlobalSavedObject* ptr, std::destroying_delete_t );`, куда выполнение передаётся без предварительного вызова деструктора.

https://godbolt.org/z/955oza6vE - тут три варианта собрал. msan ругается, если делать как выше приведено; asan ругается, если забыть деструктор позвать в спец деструкторе; и "правильный вариант".

Клешированный байт на комментарий конечно, но мне правда интересно: переопределяли new/delete зачем-нибудь, когда это и правда нужно? Может быть вообще прогресс в перфе аллокаторов виноват в том, что "и так нормально"?
