#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <memory>
#include <string>
#include <vector>

namespace mooger::desk
{
struct Parameter
{
    std::string name, label, unit;
    float minimum = 0, maximum = 1, initial = 0;
    int steps = 0;
    bool hidden = false, rebuild = false;
    std::vector<std::string> choices;
};
struct Definition
{
    std::string type, category, help, origin;
    std::vector<std::string> inputs, outputs;
    std::vector<Parameter> parameters;
};
const std::vector<Definition>& library();
const Definition* definition (const std::string&);
struct Module
{
    int id = 0;
    std::string type;
    float x = 0, y = 0;
    std::vector<float> values, data;
};
struct Wire { int source = 0, output = 0, destination = 0, input = 0; };
struct State
{
    std::vector<Module> modules;
    std::vector<Wire> wires;
    int nextId = 1;
    bool rear = false;
};
class Workbench
{
public:
    Workbench();
    ~Workbench();
    void prepare (double);
    void render (juce::AudioBuffer<float>&, const juce::MidiBuffer&, juce::AudioPlayHead*);
    State state() const;
    int add (const std::string&, float x, float y);
    int duplicate (int id);
    void remove (int id);
    bool replace (int id, const std::string&);
    void move (int id, float x, float y);
    bool connect (Wire);
    void disconnect (int id, int input);
    void setValue (int id, int parameter, float physical);
    void setData (int id, const std::vector<float>&);
    void clear();
    void setRear (bool);
    void checkpoint();
    bool undo();
    juce::ValueTree save() const;
    bool restore (const juce::ValueTree&);
    std::atomic<bool> playing { false };
    std::atomic<float> tempo { 120 }, volume { 0.2f }, meter { 0 };
    std::atomic<int> keyboardTarget { -1 }, impulse { -1 }, revision { 0 };
private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
}
