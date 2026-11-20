#include <iostream>
using namespace std;

class Engine
{
    float volume;
    int count_cylinder;
public:
    Engine() { volume = 0; count_cylinder = 0; }
    Engine(float v, int c) { volume = v; count_cylinder = c; }
    void Print() const 
    { cout << "Engine: " << volume << "L, " << count_cylinder << " cylinders" << endl; }
};

class Wheel
{
    float radius;
public:
    Wheel() { radius = 0; }
    Wheel(float r) { radius = r; }
    void Print() const 
    { cout << "Wheel radius: " << radius << endl; }
};

class Door
{
    bool lock;
public:
    Door() { lock = false; }
    Door(bool l) { lock = l; }
    void Print() const 
    { cout << "Door lock: " << (lock ? "locked" : "unlocked") << endl; }
};

class Headlight
{
    string light_color;
public:
    Headlight() { light_color = "no color"; }
    Headlight(string l) { light_color = l; }
    void Print() const 
    { cout << "Headlight color: " << light_color << endl; }
};


class Backlight
{
    string light_color;
public:
    Backlight() { light_color = "no color"; }
    Backlight(string l) { light_color = l; }
    void Print() const 
    { cout << "Backlight color: " << light_color << endl; }
};

class Body
{
    string type;
public:
    Body() { type = "no type"; }
    Body(string t) { type = t; }
    void Print() const 
    { cout << "Body type: " << type << endl; }
};

class Driver
{
    string name;
    int experience;
public:
    Driver() { name = "no driver"; experience = 0; }
    Driver(string n, int exp) { name = n; experience = exp; }
    void Print() const 
    { cout << "Driver: " << name << " (exp: " << experience << " yrs)" << endl; }
};

class Car
{
    string name;
    Headlight lights[2];
    Backlight backlights[2];
    Door doors[4];
    Engine engine;
    Wheel wheels[4];
    Body body;
    Driver* driver;
public:
    Car() : lights{ Headlight(), Headlight() }, backlights{ Backlight(), Backlight() }, doors{ Door(), Door(), Door(), Door() }, engine(), wheels{ Wheel(), Wheel(), Wheel(), Wheel() }, body() { name = "no name"; driver = nullptr; }

    Car(string n, float engVol, int cyl, float wheelRad, string bodyType, string lightCol, string backCol) : lights{ Headlight(lightCol), Headlight(lightCol) }, backlights{ Backlight(backCol), Backlight(backCol) }, doors{ Door(false), Door(false), Door(false), Door(false) }, engine(engVol, cyl), wheels{ Wheel(wheelRad), Wheel(wheelRad), Wheel(wheelRad), Wheel(wheelRad) }, body(bodyType) { name = n; driver = nullptr; }

    void AggregateDriver(Driver* d) 
    { driver = d; }

    bool RemoveDriver()
    {
        if (driver == nullptr)return false;
        driver = nullptr;
        return true;
    }

    void Print() const
    {
        cout << "=== Car: " << name << " ===" << endl;
        body.Print();
        engine.Print();
        for (int i = 0; i < 4; i++) { cout << "[" << i + 1 << "] "; wheels[i].Print(); }
        for (int i = 0; i < 4; i++) { cout << "[" << i + 1 << "] "; doors[i].Print(); }
        for (int i = 0; i < 2; i++) { cout << "[" << i + 1 << "] "; lights[i].Print(); }
        for (int i = 0; i < 2; i++) { cout << "[" << i + 1 << "] "; backlights[i].Print(); }
        if (driver != nullptr) { driver->Print(); }
        else { cout << "Driver: none" << endl; }
        cout << endl;
    }
};

int main()
{
    Car defaultCar;
    defaultCar.Print();

    Driver d1("Oleh", 5);
    Car sedan("Toyota Corolla", 1.8f, 4, 16.0f, "Sedan", "White", "Red");

    sedan.AggregateDriver(&d1);
    sedan.Print();

    cout << "RemoveDriver (1st call): " << (sedan.RemoveDriver() ? "removed" : "none") << endl;
    cout << "RemoveDriver (2nd call): " << (sedan.RemoveDriver() ? "removed" : "none") << endl;
    sedan.Print();

}