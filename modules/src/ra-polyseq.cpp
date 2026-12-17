// ============================================================
// fname metadata — friendly panel label names
// Read by util/gen-panel.mjs for the rendered SVG label text.
// Overrides the configParam/Input/Output tooltip names.
// ============================================================
// fname: CV_INPUT "Poly In"
// fname: CV_OUTPUT "Poly Out"
// fname: GATE_OUTPUT "Gate"
// fname: TRIG_OUTPUT "Trig"
// fname: END_OUTPUT "End"
// fname: WRITE_PARAM "Write"
// fname: WRITE_TRIG_INPUT "Write tr"
// fname: REST_PARAM "Rest"
// fname: REST_TRIG_INPUT "Rest tr"
// fname: CLEAR_PARAM "Clear"
// fname: CLEAR_TRIG_INPUT "Clear tr"
// fname: RESET_PARAM "Reset"
// fname: RESET_TRIG_INPUT "Reset tr"
// fname: STEP_PREV_PARAM "Prev"
// fname: STEP_PREV_TRIG_INPUT "Prev tr"
// fname: STEP_NEXT_PARAM "Next"
// fname: STEP_NEXT_TRIG_INPUT "Next tr"
// fname: RUN_PARAM "Run"
// fname: RUN_INPUT "Run"
#include "ra-components.hpp"

using namespace rack;

extern Plugin *pluginInstance;

static constexpr int POLY_CHANNELS = 16;

struct PolyStep {
    bool rest = false;
    int channels = 1;
    float voltage[POLY_CHANNELS] = {};
};

struct RaPolySeqModule : Module {
    enum ParamIds {
        WRITE_PARAM,
        REST_PARAM,
        CLEAR_PARAM,
        RESET_PARAM,
        STEP_PREV_PARAM,
        STEP_NEXT_PARAM,
        RUN_PARAM,
        NUM_PARAMS
    };
    enum InputIds {
        CV_INPUT,
        WRITE_TRIG_INPUT,
        REST_TRIG_INPUT,
        CLEAR_TRIG_INPUT,
        RESET_TRIG_INPUT,
        STEP_PREV_TRIG_INPUT,
        STEP_NEXT_TRIG_INPUT,
        RUN_INPUT,
        NUM_INPUTS
    };
    enum OutputIds {
        CV_OUTPUT,
        GATE_OUTPUT,
        TRIG_OUTPUT,
        END_OUTPUT,
        NUM_OUTPUTS
    };
    enum LightIds {
        RUN_LIGHT,
        NUM_LIGHTS
    };

    std::vector<PolyStep> seq;
    int currentPos = 0;
    bool running = false;

    dsp::SchmittTrigger writeBtnTrigger;
    dsp::SchmittTrigger restBtnTrigger;
    dsp::SchmittTrigger clearBtnTrigger;
    dsp::SchmittTrigger resetBtnTrigger;
    dsp::SchmittTrigger stepPrevBtnTrigger;
    dsp::SchmittTrigger stepNextBtnTrigger;
    dsp::SchmittTrigger runBtnTrigger;
    dsp::SchmittTrigger writeExtTrigger;
    dsp::SchmittTrigger restExtTrigger;
    dsp::SchmittTrigger clearExtTrigger;
    dsp::SchmittTrigger resetExtTrigger;
    dsp::SchmittTrigger stepPrevExtTrigger;
    dsp::SchmittTrigger stepNextExtTrigger;

    dsp::PulseGenerator trigPulse[POLY_CHANNELS];
    dsp::PulseGenerator endPulse;

    RaPolySeqModule() {
        config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
        configParam(WRITE_PARAM, 0.f, 1.f, 0.f, "Write");
        configParam(REST_PARAM, 0.f, 1.f, 0.f, "Rest");
        configParam(CLEAR_PARAM, 0.f, 1.f, 0.f, "Clear");
        configParam(RESET_PARAM, 0.f, 1.f, 0.f, "Reset position");
        configParam(STEP_PREV_PARAM, 0.f, 1.f, 0.f, "Step prev");
        configParam(STEP_NEXT_PARAM, 0.f, 1.f, 0.f, "Step next");
        configParam(RUN_PARAM, 0.f, 1.f, 0.f, "Run");
        configInput(CV_INPUT, "Poly pitch CV (1V/oct)");
        configInput(WRITE_TRIG_INPUT, "Write trigger");
        configInput(REST_TRIG_INPUT, "Rest trigger");
        configInput(CLEAR_TRIG_INPUT, "Clear trigger");
        configInput(RESET_TRIG_INPUT, "Reset position trigger");
        configInput(STEP_PREV_TRIG_INPUT, "Step prev trigger");
        configInput(STEP_NEXT_TRIG_INPUT, "Step next trigger");
        configInput(RUN_INPUT, "Run");
        configOutput(CV_OUTPUT, "Poly pitch CV");
        configOutput(GATE_OUTPUT, "Poly gate");
        configOutput(TRIG_OUTPUT, "Poly step trigger");
        configOutput(END_OUTPUT, "Sequence end");
        configLight(RUN_LIGHT, "Run");
    }

    void onReset() override {
        seq.clear();
        currentPos = 0;
        running = false;
    }

    void writeStep() {
        PolyStep s;
        int inChannels = inputs[CV_INPUT].getChannels();
        s.channels = clamp(inChannels, 1, POLY_CHANNELS);
        for (int c = 0; c < s.channels; c++)
            s.voltage[c] = inputs[CV_INPUT].getPolyVoltage(c);
        if (currentPos >= (int)seq.size())
            seq.push_back(s);
        else
            seq[currentPos] = s;
        currentPos++;
    }

    void insertRest() {
        PolyStep s;
        s.rest = true;
        s.channels = 1;
        if (currentPos >= (int)seq.size())
            seq.push_back(s);
        else
            seq[currentPos] = s;
        currentPos++;
    }

    void fireStepTriggers() {
        for (int c = 0; c < POLY_CHANNELS; c++)
            trigPulse[c].trigger(1e-3f);
    }

    void stepNext() {
        if (seq.empty()) return;
        currentPos++;
        fireStepTriggers();
        if (currentPos >= (int)seq.size()) {
            currentPos = 0;
            endPulse.trigger(1e-3f);
        }
    }

    void stepPrev() {
        if (seq.empty()) return;
        currentPos--;
        if (currentPos < 0)
            currentPos = (int)seq.size() - 1;
        fireStepTriggers();
    }

    void process(const ProcessArgs &args) override {
        if (writeBtnTrigger.process(params[WRITE_PARAM].getValue() * 10.f) ||
            writeExtTrigger.process(inputs[WRITE_TRIG_INPUT].getVoltage()))
            writeStep();

        if (restBtnTrigger.process(params[REST_PARAM].getValue() * 10.f) ||
            restExtTrigger.process(inputs[REST_TRIG_INPUT].getVoltage()))
            insertRest();

        if (clearBtnTrigger.process(params[CLEAR_PARAM].getValue() * 10.f) ||
            clearExtTrigger.process(inputs[CLEAR_TRIG_INPUT].getVoltage())) {
            seq.clear();
            currentPos = 0;
            running = false;
        }

        if (resetBtnTrigger.process(params[RESET_PARAM].getValue() * 10.f) ||
            resetExtTrigger.process(inputs[RESET_TRIG_INPUT].getVoltage())) {
            currentPos = 0;
            fireStepTriggers();
        }

        if (stepNextBtnTrigger.process(params[STEP_NEXT_PARAM].getValue() * 10.f))
            stepNext();
        if (stepPrevBtnTrigger.process(params[STEP_PREV_PARAM].getValue() * 10.f))
            stepPrev();

        if (runBtnTrigger.process(params[RUN_PARAM].getValue() * 10.f))
            running = !running;
        bool runActive = running || inputs[RUN_INPUT].getVoltage() > 1.f;
        lights[RUN_LIGHT].setBrightness(runActive ? 1.f : 0.f);

        if (runActive) {
            if (stepNextExtTrigger.process(inputs[STEP_NEXT_TRIG_INPUT].getVoltage()))
                stepNext();
            if (stepPrevExtTrigger.process(inputs[STEP_PREV_TRIG_INPUT].getVoltage()))
                stepPrev();
        }

        bool hasStep = !seq.empty() && currentPos >= 0 && currentPos < (int)seq.size();
        bool active = hasStep && !seq[currentPos].rest;
        int channels = active ? clamp(seq[currentPos].channels, 1, POLY_CHANNELS) : 1;

        outputs[CV_OUTPUT].setChannels(channels);
        outputs[GATE_OUTPUT].setChannels(channels);
        outputs[TRIG_OUTPUT].setChannels(channels);

        for (int c = 0; c < channels; c++) {
            float cv = active ? seq[currentPos].voltage[c] : 0.f;
            outputs[CV_OUTPUT].setVoltage(cv, c);
            outputs[GATE_OUTPUT].setVoltage(active ? 10.f : 0.f, c);
            outputs[TRIG_OUTPUT].setVoltage(trigPulse[c].process(args.sampleTime) ? 10.f : 0.f, c);
        }
        outputs[END_OUTPUT].setVoltage(endPulse.process(args.sampleTime) ? 10.f : 0.f);
    }

    json_t *dataToJson() override {
        json_t *rootJ = json_object();
        json_object_set_new(rootJ, "running", json_boolean(running));
        json_object_set_new(rootJ, "currentPos", json_integer(currentPos));
        json_t *seqJ = json_array();
        for (const PolyStep &s : seq) {
            json_t *stepJ = json_object();
            json_object_set_new(stepJ, "rest", json_boolean(s.rest));
            json_object_set_new(stepJ, "channels", json_integer(s.channels));
            json_t *voltagesJ = json_array();
            for (int c = 0; c < POLY_CHANNELS; c++)
                json_array_append_new(voltagesJ, json_real(s.voltage[c]));
            json_object_set_new(stepJ, "voltage", voltagesJ);
            json_array_append_new(seqJ, stepJ);
        }
        json_object_set_new(rootJ, "seq", seqJ);
        return rootJ;
    }

    void dataFromJson(json_t *rootJ) override {
        json_t *runningJ = json_object_get(rootJ, "running");
        if (runningJ)
            running = json_boolean_value(runningJ);
        json_t *seqJ = json_object_get(rootJ, "seq");
        seq.clear();
        if (seqJ) {
            size_t n = json_array_size(seqJ);
            for (size_t i = 0; i < n; i++) {
                json_t *stepJ = json_array_get(seqJ, i);
                PolyStep s;
                if (stepJ) {
                    json_t *restJ = json_object_get(stepJ, "rest");
                    if (restJ)
                        s.rest = json_boolean_value(restJ);
                    json_t *channelsJ = json_object_get(stepJ, "channels");
                    if (channelsJ)
                        s.channels = clamp((int)json_integer_value(channelsJ), 1, POLY_CHANNELS);
                    json_t *voltagesJ = json_object_get(stepJ, "voltage");
                    if (voltagesJ) {
                        for (int c = 0; c < POLY_CHANNELS; c++) {
                            json_t *vJ = json_array_get(voltagesJ, c);
                            if (vJ)
                                s.voltage[c] = (float)json_number_value(vJ);
                        }
                    }
                }
                seq.push_back(s);
            }
        }
        json_t *posJ = json_object_get(rootJ, "currentPos");
        if (posJ)
            currentPos = clamp((int)json_integer_value(posJ), 0, (int)seq.size());
        else
            currentPos = 0;
    }
};

struct RaPolySeqWidget : ModuleWidget {
    RaPolySeqWidget(RaPolySeqModule *module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/ra-polyseq.svg")));

        addChild(createWidget<RaScrew>(Vec(0, 0)));
        addChild(createWidget<RaScrew>(Vec(box.size.x - RACK_GRID_WIDTH, 0)));
        addChild(createWidget<RaScrew>(Vec(0, box.size.y - RACK_GRID_WIDTH)));
        addChild(createWidget<RaScrew>(Vec(box.size.x - RACK_GRID_WIDTH, box.size.y - RACK_GRID_WIDTH)));

        float x[] = {25.f, 70.f, 115.f};
        float y = 52.f;
        float rowH = 42.f;

        // Row 1: poly CV in/out and gate out
        addInput(createInputCentered<RaPort>(Vec(x[0], y), module, RaPolySeqModule::CV_INPUT));
        addOutput(createOutputCentered<RaPort>(Vec(x[1], y), module, RaPolySeqModule::CV_OUTPUT));
        addOutput(createOutputCentered<RaPort>(Vec(x[2], y), module, RaPolySeqModule::GATE_OUTPUT));

        // Row 2: Write button/trig, trig out
        y += rowH;
        addParam(createParamCentered<RaButton>(Vec(x[0], y), module, RaPolySeqModule::WRITE_PARAM));
        addInput(createInputCentered<RaPort>(Vec(x[1], y), module, RaPolySeqModule::WRITE_TRIG_INPUT));
        addOutput(createOutputCentered<RaPort>(Vec(x[2], y), module, RaPolySeqModule::TRIG_OUTPUT));

        // Row 3: Rest button/trig, end out
        y += rowH;
        addParam(createParamCentered<RaButton>(Vec(x[0], y), module, RaPolySeqModule::REST_PARAM));
        addInput(createInputCentered<RaPort>(Vec(x[1], y), module, RaPolySeqModule::REST_TRIG_INPUT));
        addOutput(createOutputCentered<RaPort>(Vec(x[2], y), module, RaPolySeqModule::END_OUTPUT));

        // Row 4: Clear button/trig
        y += rowH;
        addParam(createParamCentered<RaButton>(Vec(x[0], y), module, RaPolySeqModule::CLEAR_PARAM));
        addInput(createInputCentered<RaPort>(Vec(x[1], y), module, RaPolySeqModule::CLEAR_TRIG_INPUT));

        // Row 5: Reset button/trig
        y += rowH;
        addParam(createParamCentered<RaButton>(Vec(x[0], y), module, RaPolySeqModule::RESET_PARAM));
        addInput(createInputCentered<RaPort>(Vec(x[1], y), module, RaPolySeqModule::RESET_TRIG_INPUT));

        // Row 6: Step prev button/trig
        y += rowH;
        addParam(createParamCentered<RaButton>(Vec(x[0], y), module, RaPolySeqModule::STEP_PREV_PARAM));
        addInput(createInputCentered<RaPort>(Vec(x[1], y), module, RaPolySeqModule::STEP_PREV_TRIG_INPUT));

        // Row 7: Step next button/trig
        y += rowH;
        addParam(createParamCentered<RaButton>(Vec(x[0], y), module, RaPolySeqModule::STEP_NEXT_PARAM));
        addInput(createInputCentered<RaPort>(Vec(x[1], y), module, RaPolySeqModule::STEP_NEXT_TRIG_INPUT));

        // Row 8: Run button/trig
        y += rowH;
        addParam(createLightParamCentered<VCVLightBezel<WhiteLight>>(Vec(x[0], y), module, RaPolySeqModule::RUN_PARAM, RaPolySeqModule::RUN_LIGHT));
        addInput(createInputCentered<RaPort>(Vec(x[1], y), module, RaPolySeqModule::RUN_INPUT));
    }
};

Model *modelRaPolySeq = createModel<RaPolySeqModule, RaPolySeqWidget>("ra-polyseq");
