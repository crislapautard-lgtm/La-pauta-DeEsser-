// Renderiza el editor real del plugin a un PNG (para revisar la interfaz en CI sin abrir un DAW).
//   ui_snapshot <salida.png> [ancho]
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;

    const juce::String outPath = argc > 1 ? juce::String (argv[1]) : juce::String ("snapshot.png");
    const int width = argc > 2 ? juce::String (argv[2]).getIntValue() : 1308;
    const int height = juce::roundToInt ((float) width * 1181.0f / 1308.0f);

    LaPautaDeEsserAudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    // Valores de la imagen de referencia: Threshold -36, Frequency 5506, Split, HighPass, Monitor Audio.
    // Se procesa una senal sibilante para que los medidores muestren algo.
    juce::AudioBuffer<float> buffer (2, 512);
    for (int block = 0; block < 40; ++block)
    {
        for (int i = 0; i < 512; ++i)
        {
            const float t = (float) (block * 512 + i) / 48000.0f;
            const float v = 0.14f * std::sin (juce::MathConstants<float>::twoPi * 8000.0f * t)
                          + 0.35f * std::sin (juce::MathConstants<float>::twoPi * 220.0f * t);
            buffer.setSample (0, i, v);
            buffer.setSample (1, i, v * 0.98f);
        }
        juce::MidiBuffer midi;
        processor.processBlock (buffer, midi);
    }

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    editor->setSize (width, height);

    // Dos pasadas del temporizador para que los medidores tomen los valores acumulados
    for (int i = 0; i < 3; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (60);

    auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);

    juce::File out (outPath);
    out.deleteFile();
    juce::FileOutputStream stream (out);
    if (! stream.openedOk())
        return 2;

    juce::PNGImageFormat png;
    if (! png.writeImageToStream (image, stream))
        return 3;

    std::printf ("snapshot %dx%d -> %s\n", image.getWidth(), image.getHeight(), outPath.toRawUTF8());
    editor.reset();
    return 0;
}
