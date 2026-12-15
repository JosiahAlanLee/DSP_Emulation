// SPDX-License-Identifier: BSD-3-Clause
#include "engine/Watchtower.hpp"
#include "../../shared/ByteBus.hpp"
#include "plugin.hpp"

struct Watchtower : Module {
    watchtower::Loop loop;
    dspemu::bus::Reader bus;
    dspemu::bus::Writer writer;
    dspemu::bus::Gate clock, reset;
    Watchtower() {
        config(3, 4, 4, 1);
        configSwitch(0, 0, 3, 0, "Tablet", {"Air", "Water", "Earth", "Fire"});
        configParam(1, 0, 155, 0, "Cell offset")->snapEnabled = true;
        configButton(2, "Recapture");
        configInput(0, "Word (ByteBus)");
        configInput(1, "Seed (V/oct)");
        configInput(2, "Loop clock (normalled to bus)");
        configInput(3, "Reset");
        configOutput(0, "Loop pitch (V/oct)");
        configOutput(1, "Letter (A=0, ByteBus)");
        configOutput(2, "Loop address (ByteBus)");
        configOutput(3, "Generation start");
        configLight(0, "Generation start");
    }
    void onReset(const ResetEvent &e) override {
        Module::onReset(e);
        loop = {};
        bus.reset();
        clock.reset();
        reset.reset();
    }
    void process(const ProcessArgs &args) override {
        auto read = [&](int id, float limit) {
            float x = params[id].getValue();
            return std::isfinite(x) ? uint8_t(std::round(std::clamp(x, 0.f, limit))) : uint8_t(0);
        };
        auto t = read(0, 3), o = read(1, 155);
        auto b = bus.process(inputs[0]);
        bool edge =
            clock.process(inputs[2].isConnected() ? inputs[2].getVoltage() : (b.clk ? 10.f : 0.f));
        bool clear = reset.process(params[2].getValue() > .5f ? 10.f : inputs[3].getVoltage());
        loop.step(t, o, inputs[1].getVoltage(), edge, clear);
        outputs[0].setVoltage(loop.pitch);
        writer.write(outputs[1], b.connected ? watchtower::lookup(t, o, b.word) : 0, b.clocked,
                     b.clk);
        writer.write(outputs[2], loop.address, true, clock.high);
        outputs[3].setVoltage(loop.start ? 10.f : 0.f);
        lights[0].setBrightnessSmooth(loop.start ? 1.f : 0.f, args.sampleTime);
    }
};
struct TowerPanel : ModuleWidget {
    TowerPanel(Watchtower *m) {
        setModule(m);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/Watchtower.svg")));
        for (int i = 0; i < 2; ++i)
            addParam(createParamCentered<RoundBlackKnob>(Vec(30 + 60 * i, 66), m, i));
        addParam(createParamCentered<TL1105>(Vec(30, 112), m, 2));
        addChild(createLightCentered<SmallLight<GreenLight>>(Vec(90, 112), m, 0));
        for (int j = 0; j < 4; ++j) {
            int x = 30 + 60 * (j % 2);
            addInput(createInputCentered<PJ301MPort>(Vec(x, 162 + 53 * (j / 2)), m, j));
            addOutput(createOutputCentered<DarkPJ301MPort>(Vec(x, 277 + 53 * (j / 2)), m, j));
        }
    }
};
Model *modelWatchtower = createModel<Watchtower, TowerPanel>("Watchtower");
