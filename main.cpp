#include <iostream>
#include <utility> // для std::move

// ==================== ЧАСТЬ 1: MyUniquePtr ====================
// Умный указатель с эксклюзивным владением (аналог std::unique_ptr)

template<typename T>
class MyUniquePtr {
private:
    T* ptr; // сырой указатель на управляемый объект

public:
    // Конструктор от сырого указателя
    explicit MyUniquePtr(T* p = nullptr) : ptr(p) {
        std::cout << "MyUniquePtr: конструктор для указателя " << ptr << std::endl;
    }

    // Деструктор - автоматически освобождает память
    ~MyUniquePtr() {
        std::cout << "MyUniquePtr: деструктор, удаляем " << ptr << std::endl;
        delete ptr;
    }

    // Запрещаем копирование (конструктор копирования удалён)
    MyUniquePtr(const MyUniquePtr& other) = delete;

    // Конструктор перемещения
    MyUniquePtr(MyUniquePtr&& other) noexcept : ptr(other.ptr) {
        std::cout << "MyUniquePtr: конструктор перемещения" << std::endl;
        other.ptr = nullptr; // обнуляем источник
    }

    // Запрещаем копирующее присваивание
    MyUniquePtr& operator=(const MyUniquePtr& other) = delete;

    // Оператор перемещающего присваивания
    MyUniquePtr& operator=(MyUniquePtr&& other) noexcept {
        std::cout << "MyUniquePtr: оператор перемещающего присваивания" << std::endl;
        if (this != &other) { // проверка на самоприсваивание
            delete ptr; // освобождаем текущий ресурс
            ptr = other.ptr; // перемещаем ресурс
            other.ptr = nullptr; // обнуляем источник
        }
        return *this;
    }

    // Метод get - возвращает сырой указатель
    T* get() const {
        return ptr;
    }

    // Оператор разыменования *
    T& operator*() const {
        return *ptr;
    }

    // Оператор доступа к членам ->
    T* operator->() const {
        return ptr;
    }

    // Проверка, указывает ли указатель на объект
    explicit operator bool() const {
        return ptr != nullptr;
    }

    // Метод для освобождения владения без удаления объекта
    T* release() {
        T* temp = ptr;
        ptr = nullptr;
        return temp;
    }

    // Метод для замены управляемого объекта
    void reset(T* p = nullptr) {
        delete ptr;
        ptr = p;
    }
};

// ==================== ЧАСТЬ 2: MySharedPtr ====================
// Умный указатель с подсчётом ссылок (аналог std::shared_ptr)

template<typename T>
class MySharedPtr {
private:
    T* ptr;           // сырой указатель на управляемый объект
    int* refCount;    // указатель на счётчик ссылок

public:
    // Конструктор от сырого указателя
    explicit MySharedPtr(T* p = nullptr) : ptr(p), refCount(new int(1)) {
        std::cout << "MySharedPtr: конструктор, создан счётчик = 1, ptr = " << ptr << std::endl;
    }

    // Конструктор копирования - увеличиваем счётчик
    MySharedPtr(const MySharedPtr& other) : ptr(other.ptr), refCount(other.refCount) {
        if (refCount) {
            (*refCount)++;
            std::cout << "MySharedPtr: конструктор копирования, счётчик = " << *refCount << std::endl;
        }
    }

    // Конструктор перемещения
    MySharedPtr(MySharedPtr&& other) noexcept : ptr(other.ptr), refCount(other.refCount) {
        std::cout << "MySharedPtr: конструктор перемещения" << std::endl;
        other.ptr = nullptr;
        other.refCount = nullptr;
    }

    // Деструктор - уменьшаем счётчик, при достижении 0 удаляем объект и счётчик
    ~MySharedPtr() {
        if (refCount) {
            (*refCount)--;
            std::cout << "MySharedPtr: деструктор, счётчик стал = " << *refCount << std::endl;

            if (*refCount == 0) {
                std::cout << "MySharedPtr: удаляем объект " << ptr << " и счётчик" << std::endl;
                delete ptr;
                delete refCount;
            }
        }
    }

    // Оператор копирующего присваивания
    MySharedPtr& operator=(const MySharedPtr& other) {
        std::cout << "MySharedPtr: оператор копирующего присваивания" << std::endl;

        if (this != &other) {
            // Уменьшаем счётчик текущего объекта
            if (refCount) {
                (*refCount)--;
                if (*refCount == 0) {
                    delete ptr;
                    delete refCount;
                }
            }

            // Копируем данные из other
            ptr = other.ptr;
            refCount = other.refCount;

            if (refCount) {
                (*refCount)++;
                std::cout << "  счётчик теперь = " << *refCount << std::endl;
            }
        }
        return *this;
    }

    // Оператор перемещающего присваивания
    MySharedPtr& operator=(MySharedPtr&& other) noexcept {
        std::cout << "MySharedPtr: оператор перемещающего присваивания" << std::endl;

        if (this != &other) {
            // Уменьшаем счётчик текущего объекта
            if (refCount) {
                (*refCount)--;
                if (*refCount == 0) {
                    delete ptr;
                    delete refCount;
                }
            }

            // Перемещаем данные из other
            ptr = other.ptr;
            refCount = other.refCount;

            // Обнуляем other
            other.ptr = nullptr;
            other.refCount = nullptr;
        }
        return *this;
    }

    // Метод get - возвращает сырой указатель
    T* get() const {
        return ptr;
    }

    // Оператор разыменования *
    T& operator*() const {
        return *ptr;
    }

    // Оператор доступа к членам ->
    T* operator->() const {
        return ptr;
    }

    // Проверка, указывает ли указатель на объект
    explicit operator bool() const {
        return ptr != nullptr;
    }

    // Метод для получения текущего счётчика ссылок
    int use_count() const {
        return refCount ? *refCount : 0;
    }
};

// ==================== ТЕСТОВЫЙ КЛАСС ====================
// Класс для демонстрации работы умных указателей

class TestObject {
private:
    int id;
    std::string name;

public:
    TestObject(int id, const std::string& name) : id(id), name(name) {
        std::cout << "  +++ Создан объект TestObject(" << id << ", \"" << name << "\")" << std::endl;
    }

    ~TestObject() {
        std::cout << "  --- Удалён объект TestObject(" << id << ", \"" << name << "\")" << std::endl;
    }

    void display() const {
        std::cout << "  Объект: id=" << id << ", name=\"" << name << "\"" << std::endl;
    }

    void setId(int newId) {
        id = newId;
    }

    int getId() const {
        return id;
    }
};

// ==================== ФУНКЦИЯ MAIN ====================

int main() {
    std::cout << "\n========== ЧАСТЬ 1: Демонстрация MyUniquePtr ==========\n\n";

    // 1. Создание MyUniquePtr
    std::cout << "1. Создание MyUniquePtr:\n";
    MyUniquePtr<TestObject> ptr1(new TestObject(1, "Первый"));
    std::cout << std::endl;

    // 2. Использование операторов * и ->
    std::cout << "2. Использование операторов * и ->:\n";
    (*ptr1).display();
    ptr1->display();
    ptr1->setId(100);
    std::cout << "  После изменения id через ->: " << ptr1->getId() << std::endl;
    std::cout << std::endl;

    // 3. Использование метода get()
    std::cout << "3. Использование метода get():\n";
    TestObject* rawPtr = ptr1.get();
    std::cout << "  Сырой указатель: " << rawPtr << std::endl;
    rawPtr->display();
    std::cout << std::endl;

    // 4. Конструктор перемещения
    std::cout << "4. Конструктор перемещения:\n";
    MyUniquePtr<TestObject> ptr2(std::move(ptr1));
    std::cout << "  ptr1.get() = " << ptr1.get() << " (должен быть nullptr)\n";
    std::cout << "  ptr2.get() = " << ptr2.get() << std::endl;
    if (ptr2) {
        ptr2->display();
    }
    std::cout << std::endl;

    // 5. Оператор перемещающего присваивания
    std::cout << "5. Оператор перемещающего присваивания:\n";
    MyUniquePtr<TestObject> ptr3(new TestObject(2, "Второй"));
    MyUniquePtr<TestObject> ptr4;
    ptr4 = std::move(ptr3);
    std::cout << "  ptr3.get() = " << ptr3.get() << " (должен быть nullptr)\n";
    if (ptr4) {
        ptr4->display();
    }
    std::cout << std::endl;

    // 6. Демонстрация автоматического удаления
    std::cout << "6. Выход из области видимости (автоматическое удаление):\n";
    {
        MyUniquePtr<TestObject> localPtr(new TestObject(3, "Локальный"));
        localPtr->display();
        std::cout << "  Выход из блока...\n";
    }
    std::cout << std::endl;

    // 7. Демонстрация метода reset()
    std::cout << "7. Демонстрация метода reset():\n";
    MyUniquePtr<TestObject> ptr5(new TestObject(4, "Четвёртый"));
    ptr5->display();
    ptr5.reset(new TestObject(5, "Пятый"));
    ptr5->display();
    std::cout << std::endl;

    // 8. Демонстрация метода release()
    std::cout << "8. Демонстрация метода release():\n";
    MyUniquePtr<TestObject> ptr6(new TestObject(6, "Шестой"));
    TestObject* releasedPtr = ptr6.release();
    std::cout << "  Освобождён указатель: " << releasedPtr << std::endl;
    releasedPtr->display();
    std::cout << "  ptr6.get() = " << ptr6.get() << " (должен быть nullptr)\n";
    std::cout << "  Вручную удаляем освобождённый объект:\n";
    delete releasedPtr;
    std::cout << std::endl;

    std::cout << "\n========== ЧАСТЬ 2: Демонстрация MySharedPtr ==========\n\n";

    // 1. Создание MySharedPtr
    std::cout << "1. Создание MySharedPtr:\n";
    MySharedPtr<TestObject> shared1(new TestObject(10, "Общий_1"));
    std::cout << "  shared1.use_count() = " << shared1.use_count() << std::endl;
    std::cout << std::endl;

    // 2. Конструктор копирования - увеличивает счётчик
    std::cout << "2. Конструктор копирования:\n";
    MySharedPtr<TestObject> shared2(shared1);
    std::cout << "  shared1.use_count() = " << shared1.use_count() << std::endl;
    std::cout << "  shared2.use_count() = " << shared2.use_count() << std::endl;
    shared2->display();
    std::cout << std::endl;

    // 3. Оператор копирующего присваивания
    std::cout << "3. Оператор копирующего присваивания:\n";
    MySharedPtr<TestObject> shared3;
    shared3 = shared1;
    std::cout << "  shared1.use_count() = " << shared1.use_count() << std::endl;
    std::cout << "  shared3.use_count() = " << shared3.use_count() << std::endl;
    std::cout << std::endl;

    // 4. Конструктор перемещения
    std::cout << "4. Конструктор перемещения:\n";
    MySharedPtr<TestObject> shared4(std::move(shared3));
    std::cout << "  shared3.get() = " << shared3.get() << " (должен быть nullptr)\n";
    std::cout << "  shared4.use_count() = " << shared4.use_count() << std::endl;
    if (shared4) {
        shared4->display();
    }
    std::cout << std::endl;

    // 5. Оператор перемещающего присваивания
    std::cout << "5. Оператор перемещающего присваивания:\n";
    MySharedPtr<TestObject> shared5(new TestObject(11, "Общий_2"));
    MySharedPtr<TestObject> shared6;
    std::cout << "  До перемещения: shared5.use_count() = " << shared5.use_count() << std::endl;
    shared6 = std::move(shared5);
    std::cout << "  После перемещения: shared5.get() = " << shared5.get() << std::endl;
    std::cout << "  shared6.use_count() = " << shared6.use_count() << std::endl;
    std::cout << std::endl;

    // 6. Демонстрация работы счётчика при выходе из области видимости
    std::cout << "6. Демонстрация работы счётчика:\n";
    {
        MySharedPtr<TestObject> localShared = shared1;
        std::cout << "  Внутри блока: use_count = " << shared1.use_count() << std::endl;
        localShared->display();
        std::cout << "  Выход из блока...\n";
    }
    std::cout << "  После выхода из блока: use_count = " << shared1.use_count() << std::endl;
    std::cout << std::endl;

    // 7. Демонстрация операторов * и ->
    std::cout << "7. Использование операторов * и ->:\n";
    (*shared1).display();
    shared1->display();
    shared1->setId(200);
    std::cout << "  После изменения: id = " << shared1->getId() << std::endl;
    std::cout << std::endl;

    // 8. Демонстрация множественного копирования
    std::cout << "8. Множественное копирование:\n";
    MySharedPtr<TestObject> shared7 = shared1;
    MySharedPtr<TestObject> shared8 = shared1;
    MySharedPtr<TestObject> shared9 = shared1;
    std::cout << "  После создания 4х копий: use_count = " << shared1.use_count() << std::endl;
    std::cout << std::endl;

    // 9. Демонстрация метода get()
    std::cout << "9. Использование метода get():\n";
    TestObject* rawSharedPtr = shared1.get();
    std::cout << "  Сырой указатель: " << rawSharedPtr << std::endl;
    rawSharedPtr->display();
    std::cout << std::endl;

    std::cout << "\n========== Выход из main (все объекты будут удалены) ==========\n";

    return 0;
}