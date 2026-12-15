// SPDX-License-Identifier: BSD-3-Clause
#include "engine/Dream.hpp"
#include "plugin.hpp"

struct NamaDream : Module {
    namadream::Dream engine;
    NamaDream() {
        config(4, 5, 2, 2);
        configSwitch(0, 0, 1, 1, "Cycle", {"Manual", "Auto 16 + 16"});
        configInput(0, "Pitch (V/oct)");
        configInput(1, "Clock or ByteBus");
        const char *names[] = {"Sleep", "Recall", "Forget"};
        for (int i = 0; i < 3; ++i) {
            configButton(i + 1, names[i]);
            configInput(i + 2, names[i]);
        }
        configOutput(0, "Dream (V/oct)");
        configOutput(1, "Playing gate");
        configLight(0, "Sleeping");
        configLight(1, "Playing");
    }
    void onReset(const ResetEvent &e) override {
        Module::onReset(e);
        engine = {};
    }
    void process(const ProcessArgs &) override {
        std::array<float, 4> gates{};
        gates[0] = inputs[1].getVoltage(inputs[1].getChannels() >= 9 ? 8 : 0);
        for (int i = 1; i < 4; ++i)
            gates[i] = params[i].getValue() > .5f ? 10.f : inputs[i + 1].getVoltage();
        float pitch = engine.step(inputs[0].getVoltage(), gates, params[0].getValue() > .5f);
        outputs[0].setVoltage(pitch);
        outputs[1].setVoltage(engine.playing ? 10.f : 0.f);
        lights[0].setBrightness(engine.sleeping);
        lights[1].setBrightness(engine.playing);
    }
};
struct DreamPanel : ModuleWidget {
    DreamPanel(NamaDream *m) {
        setModule(m);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/Dream.svg")));
        addParam(createParamCentered<CKSS>(Vec(60, 64), m, 0));
        for (int j = 0; j < 2; j++) {
            int x = 30 + 60 * j;
            addInput(createInputCentered<PJ301MPort>(Vec(x, 119), m, j));
            addOutput(createOutputCentered<DarkPJ301MPort>(Vec(x, 339), m, j));
            addChild(createLightCentered<SmallLight<GreenLight>>(Vec(x, 64), m, j));
        }
        for (int j = 0; j < 3; j++) {
            int y = 175 + j * 51;
            addParam(createParamCentered<TL1105>(Vec(30, y), m, j + 1));
            addInput(createInputCentered<PJ301MPort>(Vec(90, y), m, j + 2));
        }
    }
};
Model *modelDream = createModel<NamaDream, DreamPanel>("Dream");
