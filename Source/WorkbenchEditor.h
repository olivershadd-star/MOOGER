#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
class ANKSModularProcessor;
class WorkbenchEditor final : public juce::AudioProcessorEditor, public juce::DragAndDropContainer
{
public:
    explicit WorkbenchEditor(ANKSModularProcessor&);
    ~WorkbenchEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
