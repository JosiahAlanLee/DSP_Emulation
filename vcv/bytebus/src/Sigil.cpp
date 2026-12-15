// SPDX-License-Identifier: BSD-3-Clause
#include "engine/Sigil.hpp"
#include "../../shared/ByteBus.hpp"
#include "plugin.hpp"

struct Sigil : Module {
    sigil::Reader reader;
    dspemu::bus::Reader bus;
    dspemu::bus::Writer writer;
    dspemu::bus::Gate clock, reset;
    Sigil() {
        config(3, 4, 6, 1);
        configSwitch(0, 0, 7, 0, "Path",
                     {"CZNS", "XCZ", "TOTT", "ATO", "SIAS", "RSI", "FMND", "PFM"});
        configSwitch(1, 0, 1, 0, "Direction", {"Forward", "Reverse"});
        configButton(2, "Recapture");
        configInput(0, "Word (ByteBus)");
        configInput(1, "Seed (V/oct)");
        configInput(2, "Loop clock (normalled to bus)");
        configInput(3, "Reset");
        configOutput(0, "Loop pitch (V/oct)");
        configOutput(1, "Letter (A=0, ByteBus)");
        configOutput(2, "Loop address (ByteBus)");
        configOutput(3, "Generation start");
        configOutput(4, "Cell (ByteBus)");
        configOutput(5, "Word + letter (ByteBus)");
        configLight(0, "Generation start");
    }
    void onReset(const ResetEvent &e) override {
        Module::onReset(e);
        reader = {};
        bus.reset();
        clock.reset();
        reset.reset();
    }
    void process(const ProcessArgs &args) override {
        auto read = [&](int id, float limit) {
            float x = params[id].getValue();
            return std::isfinite(x) ? uint8_t(std::round(std::clamp(x, 0.f, limit))) : uint8_t(0);
        };
        auto path = read(0, 7);
        bool reverse = read(1, 1) != 0;
        auto b = bus.process(inputs[0]);
        bool edge =
            clock.process(inputs[2].isConnected() ? inputs[2].getVoltage() : (b.clk ? 10.f : 0.f));
        bool clear = reset.process(params[2].getValue() > .5f ? 10.f : inputs[3].getVoltage());
        reader.step(path, reverse, inputs[1].getVoltage(), edge, clear, b.word);
        const auto &loop = reader.loop;
        outputs[0].setVoltage(loop.pitch);
        writer.write(outputs[1], reader.letter, true, clock.high);
        writer.write(outputs[4], reader.cell, true, clock.high);
        writer.write(outputs[5], reader.sum, true, clock.high);
        writer.write(outputs[2], loop.address, true, clock.high);
        outputs[3].setVoltage(loop.start ? 10.f : 0.f);
        lights[0].setBrightnessSmooth(loop.start ? 1.f : 0.f, args.sampleTime);
    }
};
struct SigilPanel : ModuleWidget {
    SigilPanel(Sigil *m) {
        setModule(m);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/Sigil.svg")));
        addParam(createParamCentered<RoundBlackKnob>(Vec(30, 61), m, 0));
        addParam(createParamCentered<CKSS>(Vec(90, 61), m, 1));
        addParam(createParamCentered<TL1105>(Vec(30, 104), m, 2));
        addChild(createLightCentered<SmallLight<GreenLight>>(Vec(90, 104), m, 0));
        for (int j = 0; j < 4; j++)
            addInput(
                createInputCentered<PJ301MPort>(Vec(30 + 60 * (j % 2), 150 + 44 * (j / 2)), m, j));
        for (int j = 0; j < 6; j++)
            addOutput(createOutputCentered<DarkPJ301MPort>(
                Vec(30 + 60 * (j % 2), 244 + 44 * (j / 2)), m, j));
    }
};
Model *modelSigil = createModel<Sigil, SigilPanel>("Sigil");
