// SPDX-License-Identifier: BSD-3-Clause
#include "engine/Oracle.hpp"
#include "../../shared/ByteBus.hpp"
#include "plugin.hpp"

namespace {
float boundedParam(Module &m, int id, float lo, float hi, float fallback) {
    float value = m.params[id].getValue();
    return std::isfinite(value) ? std::clamp(value, lo, hi) : fallback;
}
} // namespace
struct ByteYarrow : Module {
    enum { SEED, MODE, COINS };
    oracle::Yarrow state;
    dspemu::bus::Gate clock, reset;
    dspemu::bus::Writer writer;
    ByteYarrow() {
        config(3, 2, 4, 0);
        configParam(SEED, 0, 65535, 42, "Seed")->snapEnabled = true;
        configSwitch(MODE, 0, 2, 0, "Mode", {"Oracle", "Mutation", "Passage"});
        configSwitch(COINS, 0, 1, 0, "Distribution", {"Yarrow", "Three coins"});
        configInput(0, "Cast");
        configInput(1, "Reset");
        configOutput(0, "Present bus");
        configOutput(1, "Future bus");
        configOutput(2, "Changing lines bus");
        configOutput(3, "Moving trigger");
    }
    void onReset(const ResetEvent &e) override {
        Module::onReset(e);
        state = {};
        clock.reset();
        reset.reset();
    }
    void process(const ProcessArgs &) override {
        bool tick = state.process(
            unsigned(boundedParam(*this, SEED, 0, 65535, 42)),
            unsigned(boundedParam(*this, MODE, 0, 2, 0)), params[COINS].getValue() > .5f,
            clock.process(inputs[0].getVoltage()), reset.process(inputs[1].getVoltage()));
        writer.write(outputs[0], state.present, true, tick);
        writer.write(outputs[1], state.future, true, tick);
        writer.write(outputs[2], state.change(), true, tick);
        outputs[3].setVoltage(tick && state.change() ? 10 : 0);
    }
};
struct ByteKamea : Module {
    oracle::Kamea osc;
    dspemu::bus::Reader now, later;
    enum { ORDER, SCAN, COLUMNS, OFFSET, MORPH, GAIN };
    ByteKamea() {
        config(6, 6, 2, 0);
        configSwitch(
            ORDER, 3, 9, 4, "Order",
            {"Saturn 3", "Jupiter 4", "Mars 5", "Sun 6", "Venus 7", "Mercury 8", "Moon 9"});
        configParam(SCAN, 0, 1, 0, "Scan");
        configSwitch(COLUMNS, 0, 1, 0, "Axis", {"Rows", "Columns"});
        configParam(OFFSET, 0, 1, 0, "Partial shift");
        configParam(MORPH, 0, 1, 0, "Morph");
        configParam(GAIN, 0, 1, .5, "Gain");
        configInput(0, "Present bus");
        configInput(1, "Future bus");
        configInput(2, "Pitch (1 V/oct)");
        configInput(3, "Delta (5 to 0 V)");
        configInput(4, "Scan (10 V)");
        configInput(5, "Level (10 V)");
        configOutput(0, "Mix");
        configOutput(1, "Six banks");
    }
    void onReset(const ResetEvent &e) override {
        Module::onReset(e);
        osc = {};
        now.reset();
        later.reset();
    }
    void process(const ProcessArgs &args) override {
        auto read = [&](int i, float fallback) {
            float v = inputs[i].getNormalVoltage(fallback);
            return std::isfinite(v) ? v : fallback;
        };
        auto a = now.process(inputs[0]), b = later.process(inputs[1]);
        int mask = a.connected ? a.word : 1;
        float morph = inputs[3].isConnected() ? std::clamp(1.f - .2f * read(3, 0), 0.f, 1.f)
                                              : boundedParam(*this, MORPH, 0, 1, 0);
        float gain =
            5.f * boundedParam(*this, GAIN, 0, 1, 0.5) * std::clamp(.1f * read(5, 10), 0.f, 1.f);
        float v =
            osc.process(int(boundedParam(*this, ORDER, 3, 9, 4)),
                        boundedParam(*this, SCAN, 0, 1, 0) + .1f * read(4, 0),
                        params[COLUMNS].getValue() > .5f, boundedParam(*this, OFFSET, 0, 1, 0),
                        morph, mask, b.connected ? b.word : mask, read(2, 0), args.sampleTime);
        outputs[0].setVoltage(gain * v);
        outputs[1].setChannels(6);
        for (int i = 0; i < 6; i++)
            outputs[1].setVoltage(gain * osc.banks[i], i);
    }
};

struct OraclePanel : ModuleWidget {
    OraclePanel(Module *m, bool yarrow) {
        setModule(m);
        setPanel(createPanel(
            asset::plugin(pluginInstance, yarrow ? "res/Yarrow.svg" : "res/Kamea.svg")));
        auto knob = [&](int id, int x, int y) {
            addParam(createParamCentered<RoundBlackKnob>(Vec(x, y), m, id));
        };
        auto in = [&](int id, int x, int y) {
            addInput(createInputCentered<PJ301MPort>(Vec(x, y), m, id));
        };
        auto out = [&](int id, int x, int y) {
            addOutput(createOutputCentered<DarkPJ301MPort>(Vec(x, y), m, id));
        };
        if (yarrow) {
            knob(0, 60, 66);
            knob(1, 30, 133);
            knob(2, 90, 133);
            in(0, 30, 198);
            in(1, 90, 198);
            for (int j = 0; j < 4; j++)
                out(j, 30 + 60 * (j % 2), 264 + 62 * (j / 2));
        } else {
            for (int j = 0; j < 6; j++) {
                knob(j, 30 + 60 * (j % 2), 54 + 48 * (j / 2));
                in(j, 30 + 60 * (j % 2), 200 + 42 * (j / 2));
            }
            out(0, 30, 333);
            out(1, 90, 333);
        }
    }
};
struct YarrowPanel : OraclePanel {
    YarrowPanel(ByteYarrow *m) : OraclePanel(m, true) {}
};
struct KameaPanel : OraclePanel {
    KameaPanel(ByteKamea *m) : OraclePanel(m, false) {}
};
Model *modelYarrow = createModel<ByteYarrow, YarrowPanel>("Yarrow");
Model *modelKamea = createModel<ByteKamea, KameaPanel>("Kamea");
