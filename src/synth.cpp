/*
 * This file is part of JS80P, a synthesizer plugin.
 * Copyright (C) 2023, 2024, 2025, 2026  Attila M. Magyar
 *
 * JS80P is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * JS80P is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <algorithm>
#include <cstddef>
#include <cmath>
#include <cstring>
#include <limits>
#include <map>
#include <sstream>
#include <type_traits>

#include "js80p.hpp"
#include "midi.hpp"

#include "synth.hpp"

#include "dsp/biquad_filter.cpp"
#include "dsp/chorus.cpp"
#include "dsp/compressor.cpp"
#include "dsp/delay.cpp"
#include "dsp/distortion.cpp"
#include "dsp/echo.cpp"
#include "dsp/effect.cpp"
#include "dsp/effects.cpp"
#include "dsp/envelope.cpp"
#include "dsp/filter.cpp"
#include "dsp/gain.cpp"
#include "dsp/lfo.cpp"
#include "dsp/lfo_envelope_list.cpp"
#include "dsp/macro.cpp"
#include "dsp/math.cpp"
#include "dsp/midi_controller.cpp"
#include "dsp/mixer.cpp"
#include "dsp/noise_generator.cpp"
#include "dsp/oscillator.cpp"
#include "dsp/param.cpp"
#include "dsp/reverb.cpp"
#include "dsp/queue.cpp"
#include "dsp/peak_tracker.cpp"
#include "dsp/side_chain_compressable_effect.cpp"
#include "dsp/signal_producer.cpp"
#include "dsp/tape.cpp"
#include "dsp/wavefolder.cpp"
#include "dsp/wavetable.cpp"

#include "note_stack.cpp"
#include "random_patch.cpp"
#include "spscqueue.cpp"
#include "voice.cpp"


namespace JS80P
{

typedef std::vector<Synth::ParamId> ParamIds;
typedef std::map<Synth::ParamId, ParamIds> ToggleParamAffectedParams;

ToggleParamAffectedParams const toggle_param_affected_params{
    {Synth::ParamId::MF1LOG, {Synth::ParamId::MF1FRQ}},
    {Synth::ParamId::MF2LOG, {Synth::ParamId::MF2FRQ}},
    {Synth::ParamId::CF1LOG, {Synth::ParamId::CF1FRQ}},
    {Synth::ParamId::CF2LOG, {Synth::ParamId::CF2FRQ}},
    {Synth::ParamId::MF1QLG, {Synth::ParamId::MF1Q}},
    {Synth::ParamId::MF2QLG, {Synth::ParamId::MF2Q}},
    {Synth::ParamId::CF1QLG, {Synth::ParamId::CF1Q}},
    {Synth::ParamId::CF2QLG, {Synth::ParamId::CF2Q}},
    {Synth::ParamId::EF1LOG, {Synth::ParamId::EF1FRQ}},
    {Synth::ParamId::EF2LOG, {Synth::ParamId::EF2FRQ}},
    {Synth::ParamId::EF1QLG, {Synth::ParamId::EF1Q}},
    {Synth::ParamId::EF2QLG, {Synth::ParamId::EF2Q}},
    {Synth::ParamId::ECLOG, {Synth::ParamId::ECDF, Synth::ParamId::ECHPF}},
    {Synth::ParamId::ECLHQ, {Synth::ParamId::ECHPQ}},
    {Synth::ParamId::ECLLG, {Synth::ParamId::ECFRQ}},
    {Synth::ParamId::EELOG, {Synth::ParamId::EEDF, Synth::ParamId::EEHPF}},
    {Synth::ParamId::EELHQ, {Synth::ParamId::EEHPQ}},
    {Synth::ParamId::ERLOG, {Synth::ParamId::ERDF, Synth::ParamId::ERHPF}},
    {Synth::ParamId::ERLHQ, {Synth::ParamId::ERHPQ}},
    {Synth::ParamId::L1LOG, {Synth::ParamId::L1FRQ}},
    {Synth::ParamId::L2LOG, {Synth::ParamId::L2FRQ}},
    {Synth::ParamId::L3LOG, {Synth::ParamId::L3FRQ}},
    {Synth::ParamId::L4LOG, {Synth::ParamId::L4FRQ}},
    {Synth::ParamId::L5LOG, {Synth::ParamId::L5FRQ}},
    {Synth::ParamId::L6LOG, {Synth::ParamId::L6FRQ}},
    {Synth::ParamId::L7LOG, {Synth::ParamId::L7FRQ}},
    {Synth::ParamId::L8LOG, {Synth::ParamId::L8FRQ}},
};


std::vector<bool> Synth::initialize_supported_midi_controllers() noexcept
{
    std::vector<bool> supported_midi_controllers(
        Synth::MIDI_CONTROLLERS, false
    );

    supported_midi_controllers[ControllerId::MODULATION_WHEEL] = true;
    supported_midi_controllers[ControllerId::BREATH] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_1] = true;
    supported_midi_controllers[ControllerId::FOOT_PEDAL] = true;
    supported_midi_controllers[ControllerId::PORTAMENTO_TIME] = true;
    supported_midi_controllers[ControllerId::VOLUME] = true;
    supported_midi_controllers[ControllerId::BALANCE] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_2] = true;
    supported_midi_controllers[ControllerId::PAN] = true;
    supported_midi_controllers[ControllerId::EXPRESSION_PEDAL] = true;
    supported_midi_controllers[ControllerId::FX_CTL_1] = true;
    supported_midi_controllers[ControllerId::FX_CTL_2] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_3] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_4] = true;
    supported_midi_controllers[ControllerId::GENERAL_1] = true;
    supported_midi_controllers[ControllerId::GENERAL_2] = true;
    supported_midi_controllers[ControllerId::GENERAL_3] = true;
    supported_midi_controllers[ControllerId::GENERAL_4] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_5] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_6] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_7] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_8] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_9] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_10] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_11] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_12] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_13] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_14] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_15] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_16] = true;
    supported_midi_controllers[ControllerId::SUSTAIN_PEDAL] = true;
    supported_midi_controllers[ControllerId::SOUND_1] = true;
    supported_midi_controllers[ControllerId::SOUND_2] = true;
    supported_midi_controllers[ControllerId::SOUND_3] = true;
    supported_midi_controllers[ControllerId::SOUND_4] = true;
    supported_midi_controllers[ControllerId::SOUND_5] = true;
    supported_midi_controllers[ControllerId::SOUND_6] = true;
    supported_midi_controllers[ControllerId::SOUND_7] = true;
    supported_midi_controllers[ControllerId::SOUND_8] = true;
    supported_midi_controllers[ControllerId::SOUND_9] = true;
    supported_midi_controllers[ControllerId::SOUND_10] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_17] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_18] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_19] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_20] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_21] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_22] = true;
    supported_midi_controllers[ControllerId::FX_1] = true;
    supported_midi_controllers[ControllerId::FX_2] = true;
    supported_midi_controllers[ControllerId::FX_3] = true;
    supported_midi_controllers[ControllerId::FX_4] = true;
    supported_midi_controllers[ControllerId::FX_5] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_23] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_24] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_25] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_26] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_27] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_28] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_29] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_30] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_31] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_32] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_33] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_34] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_35] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_36] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_37] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_38] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_39] = true;
    supported_midi_controllers[ControllerId::UNDEFINED_40] = true;

    return supported_midi_controllers;
}


std::vector<bool> Synth::supported_midi_controllers = (
    Synth::initialize_supported_midi_controllers()
);


unsigned int Synth::make_rng_seed(void const* const ptr) noexcept
{
    Integer x = (Integer)ptr;
    unsigned int seed = 12345;

    for (int i = 0; i != 4; ++i) {
        seed += (unsigned int)((x >> (i * 16)) & 0xffff);
    }

    return seed % 63949;
}


Synth::ParamIdHashTable Synth::param_id_hash_table;

std::string Synth::param_names_by_id[ParamId::PARAM_ID_COUNT];


Synth::ModeParam::ModeParam(std::string const& name) noexcept
    : ByteParam(name, MODE_MIX_AND_MOD, MODE_SPLIT_AT_C4, MODE_MIX_AND_MOD)
{
}


Synth::Synth(Integer const samples_between_gc) noexcept
    : SignalProducer(
        OUT_CHANNELS,
        8                   /* NH + MODE + MIX + PM + FM + AM + INVOL + bus */
        + 45 * 2            /* Modulator::Params + Carrier::Params  */
        + POLYPHONY * 2     /* modulators + carriers                */
        + 1                 /* effects                              */
        + MACROS * Macro::PARAMS
        + (Integer)Constants::ENVELOPES * (
            ENVELOPE_FLOAT_PARAMS + ENVELOPE_DISCRETE_PARAMS
        )
        + (Integer)Constants::LFOS
    ),
    note_handling(
        "NH",
        NOTE_HANDLING_MONO,
        NOTE_HANDLING_POLY_RETRIGGER_HOLD_IGSUS,
        NOTE_HANDLING_DEFAULT
    ),
    mode("MODE"),
    mpe_settings("MPE", MPE_OFF, MPE_U01, MPE_OFF),
    modulator_add_volume(
        "MIX",
        0.0,
        1.0,
        1.0,
        0.0,
        (Envelope* const*)&envelopes_rw
    ),
    phase_modulation_level(
        "PM",
        Constants::PM_MIN,
        Constants::PM_MAX,
        Constants::PM_DEFAULT,
        0.0,
        (Envelope* const*)&envelopes_rw

    ),
    frequency_modulation_level(
        "FM",
        Constants::FM_MIN,
        Constants::FM_MAX,
        Constants::FM_DEFAULT,
        0.0,
        (Envelope* const*)&envelopes_rw

    ),
    amplitude_modulation_level(
        "AM",
        Constants::AM_MIN,
        Constants::AM_MAX,
        Constants::AM_DEFAULT,
        0.0,
        (Envelope* const*)&envelopes_rw
    ),
    modulator_params("M", (Envelope* const*)&envelopes_rw),
    carrier_params("C", (Envelope* const*)&envelopes_rw),
    input_volume("IN", 0.0, 1.0, 0.0),
    messages(MESSAGE_QUEUE_SIZE),
    bus(
        OUT_CHANNELS,
        modulators,
        modulator_params,
        carriers,
        carrier_params,
        POLYPHONY,
        modulator_add_volume,
        input_volume
    ),
    /*
    Different Synth instances should produce different noise patterns, so we're
    using an instance-dependent random seed.
    */
    rng(make_rng_seed((void const*)this)),
    samples_since_gc(0),
    samples_between_gc(samples_between_gc),
    next_voice(0),
    next_note_id(0),
    previous_note(Midi::NOTE_MAX + 1),
    previous_note_handling(NOTE_HANDLING_DEFAULT),
    is_learning(false),
    is_sustain_pedal_on(false),
    is_holding_(false),
    is_dirty_(false),
    has_cc_74(false),
    has_channel_pressure(false),
    effects(
        "E",
        bus,
        biquad_filter_shared_buffers[4],
        biquad_filter_shared_buffers[5],
        rng
    ),
    midi_controllers((MidiController* const*)midi_controllers_rw),
    macros((Macro* const*)macros_rw),
    envelopes((Envelope* const*)envelopes_rw),
    lfos((LFO* const*)lfos_rw)
{
    is_mts_esp_connected_.store(false);

    deferred_note_offs.reserve(2 * POLYPHONY);

    allocate_buffers();

    for (int i = 0; i != (int)ParamId::PARAM_ID_COUNT; ++i) {
        param_ratios[i].store(0.0);
        controller_assignments[i].store(ControllerId::NONE);

        sample_evaluated_float_params[i] = NULL;
        block_evaluated_float_params[i] = NULL;
        byte_params[i] = NULL;
    }

    active_voices_count.store(0);

    tape_state.store(effects.tape_params.state);

    build_frequency_table();
    register_main_params();
    register_child(bus);
    register_modulator_params();
    register_carrier_params();
    register_child(effects);
    register_effects_params();

    create_envelopes();
    create_lfos();
    create_voices();
    create_midi_controllers();
    create_macros();

    modulator_params.filter_1_freq_log_scale.set_value(ToggleParam::ON);
    modulator_params.filter_2_freq_log_scale.set_value(ToggleParam::ON);
    carrier_params.filter_1_freq_log_scale.set_value(ToggleParam::ON);
    carrier_params.filter_2_freq_log_scale.set_value(ToggleParam::ON);
    effects.filter_1_freq_log_scale.set_value(ToggleParam::ON);
    effects.filter_2_freq_log_scale.set_value(ToggleParam::ON);

    channel_pressure_ctl.change_all_channels(0.0, 0.0);
    channel_pressure_ctl.clear();

    midi_controllers_rw[Midi::SUSTAIN_PEDAL]->change_all_channels(0.0, 0.0);
    midi_controllers_rw[Midi::SUSTAIN_PEDAL]->clear();

    osc_1_peak.change_all_channels(0.0, 0.0);
    osc_1_peak.clear();

    osc_2_peak.change_all_channels(0.0, 0.0);
    osc_2_peak.clear();

    vol_1_peak.change_all_channels(0.0, 0.0);
    vol_1_peak.clear();

    vol_2_peak.change_all_channels(0.0, 0.0);
    vol_2_peak.clear();

    vol_3_peak.change_all_channels(0.0, 0.0);
    vol_3_peak.clear();

    update_param_states();
}


void Synth::build_frequency_table() noexcept
{
    for (Midi::Note note = 0; note != Midi::NOTES; ++note) {
        /*
         * Not using Math::exp() and friends here, for 2 reasons:
         *  1. We go out of their domain here.
         *  2. Since this loop runs only once, we can afford favoring accuracy
         *     over speed.
         */

        Frequency const f_440hz_12tet = (Frequency)(
            std::pow(2.0, ((Frequency)note - 69.0) / 12.0) * 440.0
        );
        Frequency const f_432hz_12tet = (Frequency)(
            std::pow(2.0, ((Frequency)note - 69.0) / 12.0) * 432.0
        );

        per_channel_frequencies[0][note] = f_440hz_12tet;

        frequencies[Modulator::TUNING_440HZ_12TET][note] = f_440hz_12tet;
        frequencies[Modulator::TUNING_432HZ_12TET][note] = f_432hz_12tet;
    }

    for (Midi::Channel channel = 1; channel != Midi::CHANNELS; ++channel) {
        for (Midi::Note note = 0; note != Midi::NOTES; ++note) {
            per_channel_frequencies[channel][note] = (
                per_channel_frequencies[0][note]
            );
        }
    }
}

void Synth::register_main_params() noexcept
{
    register_param_as_child<ByteParam>(ParamId::NH, note_handling);
    register_param_as_child<ModeParam>(ParamId::MODE, mode);
    register_param_as_child<ByteParam>(ParamId::MPEST, mpe_settings);
    register_param_as_child<FloatParamS>(ParamId::MIX, modulator_add_volume);
    register_param_as_child<FloatParamS>(ParamId::PM, phase_modulation_level);

    register_param_as_child<FloatParamS>(
        ParamId::FM, frequency_modulation_level
    );

    register_param_as_child<FloatParamS>(
        ParamId::AM, amplitude_modulation_level
    );

    register_param_as_child<FloatParamS>(ParamId::INVOL, input_volume);
}


void Synth::register_modulator_params() noexcept
{
    register_param_as_child<Modulator::TuningParam>(
        ParamId::MTUN, modulator_params.tuning
    );
    register_param_as_child<OscillatorInaccuracyParam>(
        ParamId::MOIA, modulator_params.oscillator_inaccuracy
    );
    register_param_as_child<OscillatorInaccuracyParam>(
        ParamId::MOIS, modulator_params.oscillator_instability
    );

    register_param_as_child<FloatParamS>(
        ParamId::MN, modulator_params.noise_level
    );

    register_param_as_child<Modulator::Oscillator_::WaveformParam>(
        ParamId::MWFM, modulator_params.waveform
    );
    register_param_as_child<FloatParamS>(
        ParamId::MPW, modulator_params.pulse_width
    );
    register_param_as_child<FloatParamS>(
        ParamId::MAMP, modulator_params.amplitude
    );
    register_param_as_child<FloatParamB>(
        ParamId::MVS, modulator_params.velocity_sensitivity
    );
    register_param_as_child<FloatParamS>(
        ParamId::MFLD, modulator_params.folding
    );
    register_param_as_child<FloatParamB>(
        ParamId::MPRT, modulator_params.portamento_length
    );
    register_param_as_child<FloatParamB>(
        ParamId::MPRD, modulator_params.portamento_depth
    );
    register_param_as_child<FloatParamS>(
        ParamId::MDTN, modulator_params.detune
    );
    register_param_as_child<FloatParamS>(
        ParamId::MFIN, modulator_params.fine_detune
    );
    register_param_as_child<ToggleParam>(
        ParamId::MFX4, modulator_params.fine_detune_x4
    );
    register_param_as_child<FloatParamB>(ParamId::MWID, modulator_params.width);
    register_param_as_child<FloatParamS>(
        ParamId::MPAN, modulator_params.panning
    );
    register_param_as_child<FloatParamS>(
        ParamId::MVOL, modulator_params.volume
    );
    register_param_as_child<FloatParamS>(
        ParamId::MSUB, modulator_params.subharmonic_amplitude
    );

    register_param_as_child<FloatParamB>(
        ParamId::MC1, modulator_params.harmonic_0
    );
    register_param_as_child<FloatParamB>(
        ParamId::MC2, modulator_params.harmonic_1
    );
    register_param_as_child<FloatParamB>(
        ParamId::MC3, modulator_params.harmonic_2
    );
    register_param_as_child<FloatParamB>(
        ParamId::MC4, modulator_params.harmonic_3
    );
    register_param_as_child<FloatParamB>(
        ParamId::MC5, modulator_params.harmonic_4
    );
    register_param_as_child<FloatParamB>(
        ParamId::MC6, modulator_params.harmonic_5
    );
    register_param_as_child<FloatParamB>(
        ParamId::MC7, modulator_params.harmonic_6
    );
    register_param_as_child<FloatParamB>(
        ParamId::MC8, modulator_params.harmonic_7
    );
    register_param_as_child<FloatParamB>(
        ParamId::MC9, modulator_params.harmonic_8
    );
    register_param_as_child<FloatParamB>(
        ParamId::MC10, modulator_params.harmonic_9
    );

    register_param_as_child<BiquadFilterTypeParam>(
        ParamId::MF1TYP, modulator_params.filter_1_type
    );
    register_param_as_child<ToggleParam>(
        ParamId::MF1LOG, modulator_params.filter_1_freq_log_scale
    );
    register_param_as_child<ToggleParam>(
        ParamId::MF1QLG, modulator_params.filter_1_q_log_scale
    );
    register_param_as_child<FloatParamS>(
        ParamId::MF1FRQ, modulator_params.filter_1_frequency
    );
    register_param_as_child<FloatParamS>(
        ParamId::MF1Q, modulator_params.filter_1_q
    );
    register_param_as_child<FloatParamS>(
        ParamId::MF1G, modulator_params.filter_1_gain
    );
    register_param_as_child<FloatParamB>(
        ParamId::MF1FIA, modulator_params.filter_1_freq_inaccuracy
    );
    register_param_as_child<FloatParamB>(
        ParamId::MF1QIA, modulator_params.filter_1_q_inaccuracy
    );

    register_param_as_child<BiquadFilterTypeParam>(
        ParamId::MF2TYP, modulator_params.filter_2_type
    );
    register_param_as_child<ToggleParam>(
        ParamId::MF2LOG, modulator_params.filter_2_freq_log_scale
    );
    register_param_as_child<ToggleParam>(
        ParamId::MF2QLG, modulator_params.filter_2_q_log_scale
    );
    register_param_as_child<FloatParamS>(
        ParamId::MF2FRQ, modulator_params.filter_2_frequency
    );
    register_param_as_child<FloatParamS>(
        ParamId::MF2Q, modulator_params.filter_2_q
    );
    register_param_as_child<FloatParamS>(
        ParamId::MF2G, modulator_params.filter_2_gain
    );
    register_param_as_child<FloatParamB>(
        ParamId::MF2FIA, modulator_params.filter_2_freq_inaccuracy
    );
    register_param_as_child<FloatParamB>(
        ParamId::MF2QIA, modulator_params.filter_2_q_inaccuracy
    );
}


void Synth::register_carrier_params() noexcept
{
    register_param_as_child<Carrier::TuningParam>(
        ParamId::CTUN, carrier_params.tuning
    );
    register_param_as_child<OscillatorInaccuracyParam>(
        ParamId::COIA, carrier_params.oscillator_inaccuracy
    );
    register_param_as_child<OscillatorInaccuracyParam>(
        ParamId::COIS, carrier_params.oscillator_instability
    );

    register_param_as_child<FloatParamS>(
        ParamId::CN, carrier_params.noise_level
    );

    register_param_as_child<Carrier::Oscillator_::WaveformParam>(
        ParamId::CWFM, carrier_params.waveform
    );
    register_param_as_child<FloatParamS>(
        ParamId::CPW, carrier_params.pulse_width
    );
    register_param_as_child<FloatParamS>(
        ParamId::CAMP, carrier_params.amplitude
    );
    register_param_as_child<FloatParamB>(
        ParamId::CVS, carrier_params.velocity_sensitivity
    );
    register_param_as_child<FloatParamS>(ParamId::CFLD, carrier_params.folding);
    register_param_as_child<FloatParamB>(
        ParamId::CPRT, carrier_params.portamento_length
    );
    register_param_as_child<FloatParamB>(
        ParamId::CPRD, carrier_params.portamento_depth
    );
    register_param_as_child<FloatParamS>(ParamId::CDTN, carrier_params.detune);
    register_param_as_child<FloatParamS>(
        ParamId::CFIN, carrier_params.fine_detune
    );
    register_param_as_child<ToggleParam>(
        ParamId::CFX4, carrier_params.fine_detune_x4
    );
    register_param_as_child<FloatParamB>(ParamId::CWID, carrier_params.width);
    register_param_as_child<FloatParamS>(ParamId::CPAN, carrier_params.panning);
    register_param_as_child<FloatParamS>(ParamId::CVOL, carrier_params.volume);

    register_param_as_child<Distortion::TypeParam>(
        ParamId::CDTYP, carrier_params.distortion_type
    );
    register_param_as_child<FloatParamS>(
        ParamId::CDL, carrier_params.distortion
    );

    register_param_as_child<FloatParamB>(
        ParamId::CC1, carrier_params.harmonic_0
    );
    register_param_as_child<FloatParamB>(
        ParamId::CC2, carrier_params.harmonic_1
    );
    register_param_as_child<FloatParamB>(
        ParamId::CC3, carrier_params.harmonic_2
    );
    register_param_as_child<FloatParamB>(
        ParamId::CC4, carrier_params.harmonic_3
    );
    register_param_as_child<FloatParamB>(
        ParamId::CC5, carrier_params.harmonic_4
    );
    register_param_as_child<FloatParamB>(
        ParamId::CC6, carrier_params.harmonic_5
    );
    register_param_as_child<FloatParamB>(
        ParamId::CC7, carrier_params.harmonic_6
    );
    register_param_as_child<FloatParamB>(
        ParamId::CC8, carrier_params.harmonic_7
    );
    register_param_as_child<FloatParamB>(
        ParamId::CC9, carrier_params.harmonic_8
    );
    register_param_as_child<FloatParamB>(
        ParamId::CC10, carrier_params.harmonic_9
    );

    register_param_as_child<BiquadFilterTypeParam>(
        ParamId::CF1TYP, carrier_params.filter_1_type
    );
    register_param_as_child<ToggleParam>(
        ParamId::CF1LOG, carrier_params.filter_1_freq_log_scale
    );
    register_param_as_child<ToggleParam>(
        ParamId::CF1QLG, carrier_params.filter_1_q_log_scale
    );
    register_param_as_child<FloatParamS>(
        ParamId::CF1FRQ, carrier_params.filter_1_frequency
    );
    register_param_as_child<FloatParamS>(
        ParamId::CF1Q, carrier_params.filter_1_q
    );
    register_param_as_child<FloatParamS>(
        ParamId::CF1G, carrier_params.filter_1_gain
    );
    register_param_as_child<FloatParamB>(
        ParamId::CF1FIA, carrier_params.filter_1_freq_inaccuracy
    );
    register_param_as_child<FloatParamB>(
        ParamId::CF1QIA, carrier_params.filter_1_q_inaccuracy
    );

    register_param_as_child<BiquadFilterTypeParam>(
        ParamId::CF2TYP, carrier_params.filter_2_type
    );
    register_param_as_child<ToggleParam>(
        ParamId::CF2LOG, carrier_params.filter_2_freq_log_scale
    );
    register_param_as_child<ToggleParam>(
        ParamId::CF2QLG, carrier_params.filter_2_q_log_scale
    );
    register_param_as_child<FloatParamS>(
        ParamId::CF2FRQ, carrier_params.filter_2_frequency
    );
    register_param_as_child<FloatParamS>(
        ParamId::CF2Q, carrier_params.filter_2_q
    );
    register_param_as_child<FloatParamS>(
        ParamId::CF2G, carrier_params.filter_2_gain
    );
    register_param_as_child<FloatParamB>(
        ParamId::CF2FIA, carrier_params.filter_2_freq_inaccuracy
    );
    register_param_as_child<FloatParamB>(
        ParamId::CF2QIA, carrier_params.filter_2_q_inaccuracy
    );
}


void Synth::register_effects_params() noexcept
{
    register_param<FloatParamS>(ParamId::EV1V, effects.volume_1_gain);

    register_param<Distortion::TypeParam>(
        ParamId::ED1TYP, effects.distortion_1_type
    );
    register_param<FloatParamS>(ParamId::ED1L, effects.distortion_1.level);

    register_param<Distortion::TypeParam>(
        ParamId::ED2TYP, effects.distortion_2_type
    );
    register_param<FloatParamS>(ParamId::ED2L, effects.distortion_2.level);

    register_param<BiquadFilterTypeParam>(
        ParamId::EF1TYP, effects.filter_1_type
    );
    register_param<ToggleParam>(
        ParamId::EF1LOG, effects.filter_1_freq_log_scale
    );
    register_param<ToggleParam>(ParamId::EF1QLG, effects.filter_1_q_log_scale);
    register_param<FloatParamS>(ParamId::EF1FRQ, effects.filter_1.frequency);
    register_param<FloatParamS>(ParamId::EF1Q, effects.filter_1.q);
    register_param<FloatParamS>(ParamId::EF1G, effects.filter_1.gain);

    register_param<BiquadFilterTypeParam>(
        ParamId::EF2TYP, effects.filter_2_type
    );
    register_param<ToggleParam>(
        ParamId::EF2LOG, effects.filter_2_freq_log_scale
    );
    register_param<ToggleParam>(ParamId::EF2QLG, effects.filter_2_q_log_scale);
    register_param<FloatParamS>(ParamId::EF2FRQ, effects.filter_2.frequency);
    register_param<FloatParamS>(ParamId::EF2Q, effects.filter_2.q);
    register_param<FloatParamS>(ParamId::EF2G, effects.filter_2.gain);

    register_param<FloatParamS>(ParamId::EV2V, effects.volume_2_gain);

    register_param<ToggleParam>(ParamId::ETEND, effects.tape_at_end);
    register_param<FloatParamB>(ParamId::ETSTP, effects.tape_params.stop_start);
    register_param<FloatParamB>(ParamId::ETWFA, effects.tape_params.wnf_amp);
    register_param<FloatParamB>(ParamId::ETWFS, effects.tape_params.wnf_speed);
    register_param<FloatParamS>(
        ParamId::ETSAT, effects.tape_params.distortion_level
    );
    register_param<FloatParamB>(ParamId::ETCLR, effects.tape_params.color);
    register_param<FloatParamB>(ParamId::ETHSS, effects.tape_params.hiss_level);
    register_param<FloatParamS>(ParamId::ETSTR, effects.tape_params.stereo_wnf);
    register_param<Distortion::TypeParam>(
        ParamId::ETSTYP, effects.tape_params.distortion_type
    );

    register_param<Effects::Chorus<Bus>::TypeParam>(
        ParamId::ECTYP, effects.chorus.type
    );
    register_param<FloatParamS>(ParamId::ECDEL, effects.chorus.delay_time);
    register_param<FloatParamS>(ParamId::ECFRQ, effects.chorus.frequency);
    register_param<FloatParamS>(ParamId::ECDPT, effects.chorus.depth);
    register_param<FloatParamS>(ParamId::ECFB, effects.chorus.feedback);
    register_param<FloatParamS>(
        ParamId::ECDF, effects.chorus.damping_frequency
    );
    register_param<FloatParamS>(ParamId::ECDG, effects.chorus.damping_gain);
    register_param<FloatParamS>(ParamId::ECWID, effects.chorus.width);
    register_param<FloatParamS>(
        ParamId::ECHPF, effects.chorus.high_pass_frequency
    );
    register_param<FloatParamS>(ParamId::ECHPQ, effects.chorus.high_pass_q);
    register_param<FloatParamS>(ParamId::ECWET, effects.chorus.wet);
    register_param<FloatParamS>(ParamId::ECDRY, effects.chorus.dry);
    register_param<ToggleParam>(ParamId::ECSYN, effects.chorus.tempo_sync);
    register_param<ToggleParam>(
        ParamId::ECLOG, effects.chorus.log_scale_filter_frequencies
    );
    register_param<ToggleParam>(
        ParamId::ECLHQ, effects.chorus.log_scale_high_pass_q
    );
    register_param<ToggleParam>(
        ParamId::ECLLG, effects.chorus.log_scale_lfo_frequency
    );

    register_param<FloatParamS>(ParamId::EEDEL, effects.echo.delay_time);
    register_param<FloatParamS>(ParamId::EEINV, effects.echo.input_volume);
    register_param<FloatParamS>(ParamId::EEFB, effects.echo.feedback);
    register_param<FloatParamS>(ParamId::EEDST, effects.echo.distortion_level);
    register_param<FloatParamS>(ParamId::EEDF, effects.echo.damping_frequency);
    register_param<FloatParamS>(ParamId::EEDG, effects.echo.damping_gain);
    register_param<FloatParamS>(ParamId::EEWID, effects.echo.width);
    register_param<FloatParamS>(
        ParamId::EEHPF, effects.echo.high_pass_frequency
    );
    register_param<FloatParamS>(ParamId::EEHPQ, effects.echo.high_pass_q);
    register_param<FloatParamB>(
        ParamId::EECTH, effects.echo.side_chain_compression_threshold
    );
    register_param<FloatParamB>(
        ParamId::EECAT, effects.echo.side_chain_compression_attack_time
    );
    register_param<FloatParamB>(
        ParamId::EECRL, effects.echo.side_chain_compression_release_time
    );
    register_param<FloatParamB>(
        ParamId::EECR, effects.echo.side_chain_compression_ratio
    );
    register_param<CompressionModeParam>(
        ParamId::EECM, effects.echo.side_chain_compression_mode
    );
    register_param<FloatParamS>(ParamId::EEWET, effects.echo.wet);
    register_param<FloatParamS>(ParamId::EEDRY, effects.echo.dry);
    register_param<ToggleParam>(ParamId::EESYN, effects.echo.tempo_sync);
    register_param<ToggleParam>(
        ParamId::EELOG, effects.echo.log_scale_frequencies
    );
    register_param<ToggleParam>(
        ParamId::EELHQ, effects.echo.log_scale_high_pass_q
    );
    register_param<ToggleParam>(ParamId::EER1, effects.echo.reversed_1);
    register_param<ToggleParam>(ParamId::EER2, effects.echo.reversed_2);

    register_param<Effects::Reverb<Bus>::TypeParam>(
        ParamId::ERTYP, effects.reverb.type
    );
    register_param<FloatParamS>(ParamId::ERRS, effects.reverb.room_size);
    register_param<FloatParamS>(
        ParamId::ERRR, effects.reverb.room_reflectivity
    );
    register_param<FloatParamS>(
        ParamId::ERDST, effects.reverb.distortion_level
    );
    register_param<FloatParamS>(
        ParamId::ERDF, effects.reverb.damping_frequency
    );
    register_param<FloatParamS>(ParamId::ERDG, effects.reverb.damping_gain);
    register_param<FloatParamS>(ParamId::ERWID, effects.reverb.width);
    register_param<FloatParamS>(
        ParamId::ERHPF, effects.reverb.high_pass_frequency
    );
    register_param<FloatParamS>(ParamId::ERHPQ, effects.reverb.high_pass_q);
    register_param<FloatParamB>(
        ParamId::ERCTH, effects.reverb.side_chain_compression_threshold
    );
    register_param<FloatParamB>(
        ParamId::ERCAT, effects.reverb.side_chain_compression_attack_time
    );
    register_param<FloatParamB>(
        ParamId::ERCRL, effects.reverb.side_chain_compression_release_time
    );
    register_param<FloatParamB>(
        ParamId::ERCR, effects.reverb.side_chain_compression_ratio
    );
    register_param<CompressionModeParam>(
        ParamId::ERCM, effects.reverb.side_chain_compression_mode
    );
    register_param<FloatParamS>(ParamId::ERWET, effects.reverb.wet);
    register_param<FloatParamS>(ParamId::ERDRY, effects.reverb.dry);
    register_param<ToggleParam>(
        ParamId::ERLOG, effects.reverb.log_scale_frequencies
    );
    register_param<ToggleParam>(
        ParamId::ERLHQ, effects.reverb.log_scale_high_pass_q
    );

    register_param<FloatParamS>(ParamId::EV3V, effects.volume_3_gain);
}


void Synth::create_voices() noexcept
{
    for (Integer i = 0; i != POLYPHONY; ++i) {
        synced_oscillator_inaccuracies[i] = (
            new OscillatorInaccuracy(calculate_inaccuracy_seed(i))
        );

        modulators[i] = new Modulator(
            rng,
            frequencies,
            per_channel_frequencies,
            *synced_oscillator_inaccuracies[i],
            calculate_inaccuracy_seed((i + 23) % POLYPHONY),
            modulator_params,
            modulator_add_volume,
            &biquad_filter_shared_buffers[0],
            &biquad_filter_shared_buffers[1]
        );
        register_child(*modulators[i]);

        carriers[i] = new Carrier(
            rng,
            frequencies,
            per_channel_frequencies,
            *synced_oscillator_inaccuracies[i],
            calculate_inaccuracy_seed((POLYPHONY - i + 41) % POLYPHONY),
            carrier_params,
            modulators[i]->modulation_out,
            amplitude_modulation_level,
            frequency_modulation_level,
            phase_modulation_level,
            &biquad_filter_shared_buffers[2],
            &biquad_filter_shared_buffers[3]
        );
        register_child(*carriers[i]);
    }

    clear_midi_note_to_voice_assignments();
}


void Synth::create_midi_controllers() noexcept
{
    for (Integer i = 0; i != MIDI_CONTROLLERS; ++i) {
        midi_controllers_rw[i] = (
            is_supported_midi_controller((ControllerId)i)
                ? new MidiController()
                : NULL
        );
    }
}


void Synth::create_macros() noexcept
{
    Integer next_id = ParamId::M1MID;

    for (Integer i = 0; i != MACROS; ++i) {
        /*
        Macros used to be called Flexible Controllers, hence the F for
        backward-compatibility.
        */
        Macro* const macro = new Macro(std::string("F") + to_string(i + 1));

        macros_rw[i] = macro;

        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, macro->midpoint
        );
        register_param_as_child<FloatParamB>((ParamId)next_id++, macro->input);
        register_param_as_child<FloatParamB>((ParamId)next_id++, macro->min);
        register_param_as_child<FloatParamB>((ParamId)next_id++, macro->max);
        register_param_as_child<FloatParamB>((ParamId)next_id++, macro->scale);
        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, macro->distortion
        );
        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, macro->randomness
        );
    }

    next_id = ParamId::M1DCV;

    for (Integer i = 0; i != MACROS; ++i) {
        register_param_as_child<Macro::DistortionCurveParam>(
            (ParamId)next_id++, macros_rw[i]->distortion_curve
        );
    }
}


void Synth::create_envelopes() noexcept
{
    Integer next_id = ParamId::N1SCL;

    for (Byte i = 0; i != Constants::ENVELOPES; ++i) {
        Envelope* const envelope = new Envelope(
            std::string("N") + to_string((Integer)(i + 1))
        );
        envelopes_rw[i] = envelope;

        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, envelope->scale
        );
        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, envelope->initial_value
        );
        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, envelope->delay_time
        );
        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, envelope->attack_time
        );
        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, envelope->peak_value
        );
        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, envelope->hold_time
        );
        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, envelope->decay_time
        );
        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, envelope->sustain_value
        );
        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, envelope->release_time
        );
        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, envelope->final_value
        );
        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, envelope->time_inaccuracy
        );
        register_param_as_child<FloatParamB>(
            (ParamId)next_id++, envelope->value_inaccuracy
        );
    }

    register_param_as_child<ByteParam>(
        ParamId::N1UPD, envelopes_rw[0]->update_mode
    );
    register_param_as_child<ByteParam>(
        ParamId::N2UPD, envelopes_rw[1]->update_mode
    );
    register_param_as_child<ByteParam>(
        ParamId::N3UPD, envelopes_rw[2]->update_mode
    );
    register_param_as_child<ByteParam>(
        ParamId::N4UPD, envelopes_rw[3]->update_mode
    );
    register_param_as_child<ByteParam>(
        ParamId::N5UPD, envelopes_rw[4]->update_mode
    );
    register_param_as_child<ByteParam>(
        ParamId::N6UPD, envelopes_rw[5]->update_mode
    );
    register_param_as_child<ByteParam>(
        ParamId::N7UPD, envelopes_rw[6]->update_mode
    );
    register_param_as_child<ByteParam>(
        ParamId::N8UPD, envelopes_rw[7]->update_mode
    );
    register_param_as_child<ByteParam>(
        ParamId::N9UPD, envelopes_rw[8]->update_mode
    );
    register_param_as_child<ByteParam>(
        ParamId::N10UPD, envelopes_rw[9]->update_mode
    );
    register_param_as_child<ByteParam>(
        ParamId::N11UPD, envelopes_rw[10]->update_mode
    );
    register_param_as_child<ByteParam>(
        ParamId::N12UPD, envelopes_rw[11]->update_mode
    );

    register_param_as_child<ToggleParam>(
        ParamId::N1SYN, envelopes_rw[0]->tempo_sync
    );
    register_param_as_child<ToggleParam>(
        ParamId::N2SYN, envelopes_rw[1]->tempo_sync
    );
    register_param_as_child<ToggleParam>(
        ParamId::N3SYN, envelopes_rw[2]->tempo_sync
    );
    register_param_as_child<ToggleParam>(
        ParamId::N4SYN, envelopes_rw[3]->tempo_sync
    );
    register_param_as_child<ToggleParam>(
        ParamId::N5SYN, envelopes_rw[4]->tempo_sync
    );
    register_param_as_child<ToggleParam>(
        ParamId::N6SYN, envelopes_rw[5]->tempo_sync
    );
    register_param_as_child<ToggleParam>(
        ParamId::N7SYN, envelopes_rw[6]->tempo_sync
    );
    register_param_as_child<ToggleParam>(
        ParamId::N8SYN, envelopes_rw[7]->tempo_sync
    );
    register_param_as_child<ToggleParam>(
        ParamId::N9SYN, envelopes_rw[8]->tempo_sync
    );
    register_param_as_child<ToggleParam>(
        ParamId::N10SYN, envelopes_rw[9]->tempo_sync
    );
    register_param_as_child<ToggleParam>(
        ParamId::N11SYN, envelopes_rw[10]->tempo_sync
    );
    register_param_as_child<ToggleParam>(
        ParamId::N12SYN, envelopes_rw[11]->tempo_sync
    );

    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N1ASH, envelopes_rw[0]->attack_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N2ASH, envelopes_rw[1]->attack_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N3ASH, envelopes_rw[2]->attack_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N4ASH, envelopes_rw[3]->attack_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N5ASH, envelopes_rw[4]->attack_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N6ASH, envelopes_rw[5]->attack_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N7ASH, envelopes_rw[6]->attack_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N8ASH, envelopes_rw[7]->attack_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N9ASH, envelopes_rw[8]->attack_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N10ASH, envelopes_rw[9]->attack_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N11ASH, envelopes_rw[10]->attack_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N12ASH, envelopes_rw[11]->attack_shape
    );

    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N1DSH, envelopes_rw[0]->decay_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N2DSH, envelopes_rw[1]->decay_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N3DSH, envelopes_rw[2]->decay_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N4DSH, envelopes_rw[3]->decay_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N5DSH, envelopes_rw[4]->decay_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N6DSH, envelopes_rw[5]->decay_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N7DSH, envelopes_rw[6]->decay_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N8DSH, envelopes_rw[7]->decay_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N9DSH, envelopes_rw[8]->decay_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N10DSH, envelopes_rw[9]->decay_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N11DSH, envelopes_rw[10]->decay_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N12DSH, envelopes_rw[11]->decay_shape
    );

    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N1RSH, envelopes_rw[0]->release_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N2RSH, envelopes_rw[1]->release_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N3RSH, envelopes_rw[2]->release_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N4RSH, envelopes_rw[3]->release_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N5RSH, envelopes_rw[4]->release_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N6RSH, envelopes_rw[5]->release_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N7RSH, envelopes_rw[6]->release_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N8RSH, envelopes_rw[7]->release_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N9RSH, envelopes_rw[8]->release_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N10RSH, envelopes_rw[9]->release_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N11RSH, envelopes_rw[10]->release_shape
    );
    register_param_as_child<Envelope::ShapeParam>(
        ParamId::N12RSH, envelopes_rw[11]->release_shape
    );
}


void Synth::create_lfos() noexcept
{
    Integer next_id = ParamId::L1PW;

    for (Byte i = 0; i != Constants::LFOS; ++i) {
        bool const allow_pulse_waveforms = (i & 1) == 0;
        LFO* const lfo = new LFO(
            std::string("L") + to_string((Integer)(i + 1)),
            true,
            allow_pulse_waveforms
        );
        lfos_rw[i] = lfo;

        register_child(*lfo);

        if (allow_pulse_waveforms) {
            register_param<FloatParamS>((ParamId)next_id++, lfo->pulse_width);
        }

        register_param<FloatParamS>((ParamId)next_id++, lfo->frequency);
        register_param<FloatParamS>((ParamId)next_id++, lfo->phase);
        register_param<FloatParamS>((ParamId)next_id++, lfo->min);
        register_param<FloatParamS>((ParamId)next_id++, lfo->max);
        register_param<FloatParamS>((ParamId)next_id++, lfo->amplitude);
        register_param<FloatParamS>((ParamId)next_id++, lfo->distortion);
        register_param<FloatParamS>((ParamId)next_id++, lfo->randomness);
    }

    register_param<LFO::Oscillator_::WaveformParam>(
        ParamId::L1WAV, lfos_rw[0]->waveform
    );
    register_param<LFO::Oscillator_::WaveformParam>(
        ParamId::L2WAV, lfos_rw[1]->waveform
    );
    register_param<LFO::Oscillator_::WaveformParam>(
        ParamId::L3WAV, lfos_rw[2]->waveform
    );
    register_param<LFO::Oscillator_::WaveformParam>(
        ParamId::L4WAV, lfos_rw[3]->waveform
    );
    register_param<LFO::Oscillator_::WaveformParam>(
        ParamId::L5WAV, lfos_rw[4]->waveform
    );
    register_param<LFO::Oscillator_::WaveformParam>(
        ParamId::L6WAV, lfos_rw[5]->waveform
    );
    register_param<LFO::Oscillator_::WaveformParam>(
        ParamId::L7WAV, lfos_rw[6]->waveform
    );
    register_param<LFO::Oscillator_::WaveformParam>(
        ParamId::L8WAV, lfos_rw[7]->waveform
    );

    register_param<ToggleParam>(ParamId::L1LOG, lfos_rw[0]->freq_log_scale);
    register_param<ToggleParam>(ParamId::L2LOG, lfos_rw[1]->freq_log_scale);
    register_param<ToggleParam>(ParamId::L3LOG, lfos_rw[2]->freq_log_scale);
    register_param<ToggleParam>(ParamId::L4LOG, lfos_rw[3]->freq_log_scale);
    register_param<ToggleParam>(ParamId::L5LOG, lfos_rw[4]->freq_log_scale);
    register_param<ToggleParam>(ParamId::L6LOG, lfos_rw[5]->freq_log_scale);
    register_param<ToggleParam>(ParamId::L7LOG, lfos_rw[6]->freq_log_scale);
    register_param<ToggleParam>(ParamId::L8LOG, lfos_rw[7]->freq_log_scale);

    register_param<ToggleParam>(ParamId::L1SYN, lfos_rw[0]->tempo_sync);
    register_param<ToggleParam>(ParamId::L2SYN, lfos_rw[1]->tempo_sync);
    register_param<ToggleParam>(ParamId::L3SYN, lfos_rw[2]->tempo_sync);
    register_param<ToggleParam>(ParamId::L4SYN, lfos_rw[3]->tempo_sync);
    register_param<ToggleParam>(ParamId::L5SYN, lfos_rw[4]->tempo_sync);
    register_param<ToggleParam>(ParamId::L6SYN, lfos_rw[5]->tempo_sync);
    register_param<ToggleParam>(ParamId::L7SYN, lfos_rw[6]->tempo_sync);
    register_param<ToggleParam>(ParamId::L8SYN, lfos_rw[7]->tempo_sync);

    register_param<ToggleParam>(ParamId::L1CEN, lfos_rw[0]->center);
    register_param<ToggleParam>(ParamId::L2CEN, lfos_rw[1]->center);
    register_param<ToggleParam>(ParamId::L3CEN, lfos_rw[2]->center);
    register_param<ToggleParam>(ParamId::L4CEN, lfos_rw[3]->center);
    register_param<ToggleParam>(ParamId::L5CEN, lfos_rw[4]->center);
    register_param<ToggleParam>(ParamId::L6CEN, lfos_rw[5]->center);
    register_param<ToggleParam>(ParamId::L7CEN, lfos_rw[6]->center);
    register_param<ToggleParam>(ParamId::L8CEN, lfos_rw[7]->center);

    register_param<LFO::AmplitudeEnvelopeParam>(
        ParamId::L1AEN, lfos_rw[0]->amplitude_envelope
    );
    register_param<LFO::AmplitudeEnvelopeParam>(
        ParamId::L2AEN, lfos_rw[1]->amplitude_envelope
    );
    register_param<LFO::AmplitudeEnvelopeParam>(
        ParamId::L3AEN, lfos_rw[2]->amplitude_envelope
    );
    register_param<LFO::AmplitudeEnvelopeParam>(
        ParamId::L4AEN, lfos_rw[3]->amplitude_envelope
    );
    register_param<LFO::AmplitudeEnvelopeParam>(
        ParamId::L5AEN, lfos_rw[4]->amplitude_envelope
    );
    register_param<LFO::AmplitudeEnvelopeParam>(
        ParamId::L6AEN, lfos_rw[5]->amplitude_envelope
    );
    register_param<LFO::AmplitudeEnvelopeParam>(
        ParamId::L7AEN, lfos_rw[6]->amplitude_envelope
    );
    register_param<LFO::AmplitudeEnvelopeParam>(
        ParamId::L8AEN, lfos_rw[7]->amplitude_envelope
    );
}


void Synth::allocate_buffers() noexcept
{
    for (Integer i = 0; i != BIQUAD_FILTER_SHARED_BUFFERS; ++i) {
        BiquadFilterSharedBuffers& sh_bufs = biquad_filter_shared_buffers[i];

        sh_bufs.b0_buffer = new Sample[block_size];
        sh_bufs.b1_buffer = new Sample[block_size];
        sh_bufs.b2_buffer = new Sample[block_size];
        sh_bufs.a1_buffer = new Sample[block_size];
        sh_bufs.a2_buffer = new Sample[block_size];
    }
}


void Synth::free_buffers() noexcept
{
    for (Integer i = 0; i != BIQUAD_FILTER_SHARED_BUFFERS; ++i) {
        BiquadFilterSharedBuffers& sh_bufs = biquad_filter_shared_buffers[i];

        delete[] sh_bufs.b0_buffer;
        delete[] sh_bufs.b1_buffer;
        delete[] sh_bufs.b2_buffer;
        delete[] sh_bufs.a1_buffer;
        delete[] sh_bufs.a2_buffer;

        sh_bufs.b0_buffer = NULL;
        sh_bufs.b1_buffer = NULL;
        sh_bufs.b2_buffer = NULL;
        sh_bufs.a1_buffer = NULL;
        sh_bufs.a2_buffer = NULL;
    }
}


void Synth::reallocate_buffers() noexcept
{
    free_buffers();
    allocate_buffers();
}


template<class ParamClass>
void Synth::register_param_as_child(
        ParamId const param_id,
        ParamClass& param
) noexcept {
    register_child(param);
    register_param<ParamClass>(param_id, param);
}


template<class ParamClass>
void Synth::register_param(ParamId const param_id, ParamClass& param) noexcept
{
    std::string const& name = param.get_name();

    param_id_hash_table.add(name, param_id);

    if (param_names_by_id[param_id].length() == 0) {
        param_names_by_id[param_id] = name;
    }

    size_t const index = (size_t)param_id;

    if constexpr (std::is_same<ParamClass, FloatParamS>::value) {
        sample_evaluated_float_params[index] = &param;
    } else if constexpr (std::is_same<ParamClass, FloatParamB>::value) {
        block_evaluated_float_params[index] = &param;
    } else if constexpr (std::is_base_of<ByteParam, ParamClass>::value) {
        byte_params[index] = (ByteParam*)&param;
    } else {
        JS80P_ASSERT_NOT_REACHED();
    }
}


Synth::ParamType Synth::find_param_type(ParamId const param_id) const noexcept
{
    size_t const index = (size_t)param_id;

    if (index >= (size_t)ParamId::INVALID_PARAM_ID) {
        return ParamType::INVALID_PARAM_TYPE;
    }

    if (sample_evaluated_float_params[index] != NULL) {
        return ParamType::SAMPLE_EVALUATED_FLOAT;
    }

    if (block_evaluated_float_params[index] != NULL) {
        return ParamType::BLOCK_EVALUATED_FLOAT;
    }

    if (byte_params[index] != NULL) {
        return ParamType::BYTE;
    }

    return ParamType::OTHER;
}


Synth::~Synth() noexcept
{
    for (Integer i = 0; i != POLYPHONY; ++i) {
        delete carriers[i];
        delete modulators[i];
        delete synced_oscillator_inaccuracies[i];
    }

    for (Byte i = 0; i != Constants::ENVELOPES; ++i) {
        delete envelopes[i];
    }

    for (Integer i = 0; i != MIDI_CONTROLLERS; ++i) {
        if (midi_controllers_rw[i] != NULL) {
            delete midi_controllers_rw[i];
        }
    }

    for (Byte i = 0; i != Constants::LFOS; ++i) {
        delete lfos_rw[i];
    }

    for (Integer i = 0; i != MACROS; ++i) {
        delete macros_rw[i];
    }

    free_buffers();
}


void Synth::set_sample_rate(Frequency const new_sample_rate) noexcept
{
    SignalProducer::set_sample_rate(new_sample_rate);

    samples_between_gc = std::max(
        (Integer)5000, (Integer)(new_sample_rate * 0.2)
    );
}


void Synth::set_block_size(Integer const new_block_size) noexcept
{
    if (new_block_size == this->block_size) {
        return;
    }

    SignalProducer::set_block_size(new_block_size);

    reallocate_buffers();
}


void Synth::reset() noexcept
{
    SignalProducer::reset();

    next_voice = 0;

    osc_1_peak_tracker.reset();
    osc_2_peak_tracker.reset();
    vol_1_peak_tracker.reset();
    vol_2_peak_tracker.reset();
    vol_3_peak_tracker.reset();

    active_voices_count.store(0);

    tape_state.store(effects.tape_params.state);

    /*
    Not resetting the RNG, since we don't want to keep the random noise
    deterministic.
    */
}


#ifdef JS80P_ASSERTIONS
bool Synth::is_lock_free() const noexcept
{
    bool is_lock_free = true;

    for (int i = 0; is_lock_free && i != ParamId::PARAM_ID_COUNT; ++i) {
        is_lock_free = (
            param_ratios[i].is_lock_free()
            && controller_assignments[i].is_lock_free()
        );
    }

    return (
        is_lock_free
        && messages.is_lock_free()
        && is_mts_esp_connected_.is_lock_free()
        && active_voices_count.is_lock_free()
        && tape_state.is_lock_free()
    );
}
#endif


bool Synth::is_dirty() const noexcept
{
    return is_dirty_;
}


void Synth::clear_dirty_flag() noexcept
{
    is_dirty_ = false;
}


void Synth::suspend() noexcept
{
    stop_lfos();
    this->reset();
    clear_midi_controllers();
    clear_midi_note_to_voice_assignments();
    clear_sustain();
    clear_note_stack();
}


void Synth::stop_lfos() noexcept
{
    for (Byte i = 0; i != Constants::LFOS; ++i) {
        lfos_rw[i]->stop(0.0);
    }

    effects.tape_params.stop_lfos(0.0);
    effects.chorus.stop_lfos(0.0);
}


void Synth::resume() noexcept
{
    this->reset();
    clear_midi_controllers();
    clear_midi_note_to_voice_assignments();
    start_lfos();
    clear_sustain();
    clear_note_stack();
}


Integer Synth::get_active_voices_count() const noexcept
{
    return active_voices_count.load();
}


TapeParams::State Synth::get_tape_state() const noexcept
{
    return tape_state.load();
}


bool Synth::has_mts_esp_tuning() const noexcept
{
    return (
        modulator_params.tuning.get_value() == Modulator::TUNING_MTS_ESP_NOTE_ON
        || carrier_params.tuning.get_value() == Carrier::TUNING_MTS_ESP_NOTE_ON
        || has_continuous_mts_esp_tuning()
    );
}


bool Synth::has_continuous_mts_esp_tuning() const noexcept
{
    return (
        (
            modulator_params.tuning.get_value()
            == Modulator::TUNING_MTS_ESP_CONTINUOUS
        )
        || (
            carrier_params.tuning.get_value()
            == Carrier::TUNING_MTS_ESP_CONTINUOUS
        )
    );
}


bool Synth::is_mts_esp_connected() const noexcept
{
    return is_mts_esp_connected_.load();
}


void Synth::mts_esp_connected() noexcept
{
    is_mts_esp_connected_.store(true);
}


void Synth::mts_esp_disconnected() noexcept
{
    is_mts_esp_connected_.store(false);
}


Synth::NoteTunings& Synth::collect_active_notes(
        Integer& active_notes_count
) noexcept {
    bus.collect_active_notes(active_note_tunings, active_notes_count);

    return active_note_tunings;
}


void Synth::update_note_tuning(NoteTuning const& note_tuning) noexcept
{
    if (note_tuning.is_valid() && note_tuning.frequency > 0.0) {
        per_channel_frequencies[note_tuning.channel][note_tuning.note] = (
            note_tuning.frequency
        );
    }
}


void Synth::update_note_tunings(
        NoteTunings const& note_tunings,
        Integer const count
) noexcept {
    for (Integer i = 0; i != count; ++i) {
        update_note_tuning(note_tunings[i]);
    }
}


bool Synth::is_polyphonic() const noexcept
{
    return (note_handling.get_value() & NOTE_HANDLING_MASK_POLY_OR_RETRIG) != 0;
}


bool Synth::is_monophonic() const noexcept
{
    return !is_polyphonic();
}


bool Synth::is_holding() const noexcept
{
    Byte const nh = note_handling.get_value();

    return (
        (nh & NOTE_HANDLING_MASK_HOLD) != 0
        || nh == NOTE_HANDLING_POLY_RETRIGGER_HOLD_IGSUS
    );
}


bool Synth::is_retriggering() const noexcept
{
    return (note_handling.get_value() & NOTE_HANDLING_MASK_RETRIGGER) != 0;
}


bool Synth::is_ignoring_sustain_pedal() const noexcept
{
    return (note_handling.get_value() & NOTE_HANDLING_MASK_IGSUS) != 0;
}


void Synth::start_lfos() noexcept
{
    for (Byte i = 0; i != Constants::LFOS; ++i) {
        lfos_rw[i]->start(0.0);
    }

    effects.tape_params.start_lfos(0.0);
    effects.chorus.start_lfos(0.0);
}


void Synth::note_on(
        Seconds const time_offset,
        Midi::Channel const channel,
        Midi::Note const note,
        Midi::Byte const velocity
) noexcept {
    Midi::Channel const mpe_channel = map_mpe_channel(channel);

    if (mpe_channel == Midi::INVALID_CHANNEL) {
        return;
    }

    Number const velocity_float = midi_byte_to_float(velocity);

    reset_voice_statuses();
    note_stack.push(channel, note, velocity_float);

    if (is_polyphonic()) {
        change_midi_controller(
            this->triggered_velocity, mpe_channel, time_offset, velocity_float
        );
        change_midi_controller(
            this->triggered_note,
            mpe_channel,
            time_offset,
            midi_byte_to_float(note)
        );

        note_on_polyphonic(
            time_offset, channel, mpe_channel, note, velocity_float
        );
    } else {
        note_on_monophonic(
            time_offset, channel, mpe_channel, note, velocity_float, true
        );
    }

    update_voice_statuses();
}


bool Synth::should_sync_oscillator_inaccuracy() const noexcept
{
    return should_sync_oscillator_inaccuracy(modulator_params, carrier_params);
}


bool Synth::should_sync_oscillator_instability() const noexcept
{
    return should_sync_oscillator_instability(modulator_params, carrier_params);
}


bool Synth::should_sync_oscillator_inaccuracy(
        Modulator::Params const& modulator_params,
        Carrier::Params const& carrier_params
) noexcept {
    Byte const mod_inacc = modulator_params.oscillator_inaccuracy.get_value();
    Byte const car_inacc = carrier_params.oscillator_inaccuracy.get_value();

    return mod_inacc == car_inacc;
}


bool Synth::should_sync_oscillator_instability(
        Modulator::Params const& modulator_params,
        Carrier::Params const& carrier_params
) noexcept {
    Byte const mod_inst = modulator_params.oscillator_instability.get_value();
    Byte const car_inst = carrier_params.oscillator_instability.get_value();

    return mod_inst == car_inst;
}


void Synth::note_on_polyphonic(
        Seconds const time_offset,
        Midi::Channel const channel,
        Midi::Channel const mpe_channel,
        Midi::Note const note,
        Number const velocity
) noexcept {
    Integer const voice = midi_note_to_voice_assignments[channel][note];

    if (voice != INVALID_VOICE) {
        if (!is_retriggering()) {
            return;
        }

        trigger_note_on_voice<true>(
            voice, time_offset, channel, mpe_channel, note, velocity
        );

        return;
    }

    next_voice = (next_voice + 1) & VOICE_INDEX_MASK;

    for (Integer v = 0; v != POLYPHONY; ++v) {
        if (!(
                modulators[next_voice]->is_off_after(time_offset)
                && carriers[next_voice]->is_off_after(time_offset)
        )) {
            next_voice = (next_voice + 1) & VOICE_INDEX_MASK;
            continue;
        }

        trigger_note_on_voice<false>(
            next_voice, time_offset, channel, mpe_channel, note, velocity
        );

        break;
    }
}


template<bool retrigger>
void Synth::trigger_note_on_voice(
        Integer const voice,
        Seconds const time_offset,
        Midi::Channel const channel,
        Midi::Channel const mpe_channel,
        Midi::Note const note,
        Number const velocity
) noexcept {
    assign_voice_and_note_id(voice, channel, note);

    Byte const mode = this->mode.get_value();
    bool const should_sync_oscillator_inaccuracy = (
        this->should_sync_oscillator_inaccuracy()
    );

    Modulator& modulator = *modulators[voice];
    Carrier& carrier = *carriers[voice];

    modulator.update_inaccuracy(cached_round);
    carrier.update_inaccuracy(cached_round);

    if (mode == MODE_MIX_AND_MOD) {
        if constexpr (retrigger) {
            modulator.retrigger(
                time_offset,
                next_note_id,
                note,
                channel,
                mpe_channel,
                velocity,
                previous_note,
                should_sync_oscillator_inaccuracy
            );
            carrier.retrigger(
                time_offset,
                next_note_id,
                note,
                channel,
                mpe_channel,
                velocity,
                previous_note,
                should_sync_oscillator_inaccuracy
            );
        } else {
            modulator.note_on(
                time_offset,
                next_note_id,
                note,
                channel,
                mpe_channel,
                velocity,
                previous_note,
                should_sync_oscillator_inaccuracy
            );
            carrier.note_on(
                time_offset,
                next_note_id,
                note,
                channel,
                mpe_channel,
                velocity,
                previous_note,
                should_sync_oscillator_inaccuracy
            );
        }
    } else {
        if (note < mode + Midi::NOTE_B_2) {
            if constexpr (retrigger) {
                modulator.retrigger(
                    time_offset,
                    next_note_id,
                    note,
                    channel,
                    mpe_channel,
                    velocity,
                    previous_note,
                    should_sync_oscillator_inaccuracy
                );
            } else {
                modulator.note_on(
                    time_offset,
                    next_note_id,
                    note,
                    channel,
                    mpe_channel,
                    velocity,
                    previous_note,
                    should_sync_oscillator_inaccuracy
                );
            }
        } else {
            if constexpr (retrigger) {
                carrier.retrigger(
                    time_offset,
                    next_note_id,
                    note,
                    channel,
                    mpe_channel,
                    velocity,
                    previous_note,
                    should_sync_oscillator_inaccuracy
                );
            } else {
                carrier.note_on(
                    time_offset,
                    next_note_id,
                    note,
                    channel,
                    mpe_channel,
                    velocity,
                    previous_note,
                    should_sync_oscillator_inaccuracy
                );
            }
        }
    }

    previous_note = note;
}


void Synth::assign_voice_and_note_id(
        Integer const voice,
        Midi::Channel const channel,
        Midi::Note const note
) noexcept {
    if (JS80P_UNLIKELY(previous_note > Midi::NOTE_MAX)) {
        previous_note = note;
    }

    midi_note_to_voice_assignments[channel][note] = voice;
    next_note_id = (next_note_id + 1) & NOTE_ID_MASK;
}


void Synth::note_on_monophonic(
        Seconds const time_offset,
        Midi::Channel const channel,
        Midi::Channel const mpe_channel,
        Midi::Note const note,
        Number const velocity,
        bool const trigger_if_off
) noexcept {
    change_midi_controller(
        this->triggered_velocity, mpe_channel, time_offset, velocity
    );
    change_midi_controller(
        this->triggered_note, mpe_channel, time_offset, midi_byte_to_float(note)
    );

    Modulator* const modulator = modulators[0];
    Carrier* const carrier = carriers[0];

    bool const modulator_off = modulator->is_off_after(time_offset);
    bool const carrier_off = carrier->is_off_after(time_offset);

    if (modulator_off && carrier_off) {
        if (trigger_if_off) {
            trigger_note_on_voice<false>(
                0, time_offset, channel, mpe_channel, note, velocity
            );
        }

        return;
    }

    assign_voice_and_note_id(0, channel, note);

    Byte const mode = this->mode.get_value();
    bool const should_sync_oscillator_inaccuracy = (
        this->should_sync_oscillator_inaccuracy()
    );

    modulator->update_inaccuracy(cached_round);
    carrier->update_inaccuracy(cached_round);

    if (mode == MODE_MIX_AND_MOD) {
        trigger_note_on_voice_monophonic<Modulator>(
            *modulator,
            modulator_off,
            time_offset,
            channel,
            mpe_channel,
            note,
            velocity,
            should_sync_oscillator_inaccuracy
        );
        trigger_note_on_voice_monophonic<Carrier>(
            *carrier,
            carrier_off,
            time_offset,
            channel,
            mpe_channel,
            note,
            velocity,
            should_sync_oscillator_inaccuracy
        );
    } else {
        if (note < mode + Midi::NOTE_B_2) {
            trigger_note_on_voice_monophonic<Modulator>(
                *modulator,
                modulator_off,
                time_offset,
                channel,
                mpe_channel,
                note,
                velocity,
                should_sync_oscillator_inaccuracy
            );
            carrier->cancel_note_smoothly(time_offset);
        } else {
            modulator->cancel_note_smoothly(time_offset);
            trigger_note_on_voice_monophonic<Carrier>(
                *carrier,
                carrier_off,
                time_offset,
                channel,
                mpe_channel,
                note,
                velocity,
                should_sync_oscillator_inaccuracy
            );
        }
    }

    previous_note = note;
}


template<class VoiceClass>
void Synth::trigger_note_on_voice_monophonic(
        VoiceClass& voice,
        bool const is_off,
        Seconds const time_offset,
        Midi::Channel const channel,
        Midi::Channel const mpe_channel,
        Midi::Note const note,
        Number const velocity,
        bool const should_sync_oscillator_inaccuracy
) noexcept {
    if (is_off) {
        voice.note_on(
            time_offset,
            next_note_id,
            note,
            channel,
            mpe_channel,
            velocity,
            previous_note,
            should_sync_oscillator_inaccuracy
        );
    } else if (voice.is_released()) {
        voice.retrigger(
            time_offset,
            next_note_id,
            note,
            channel,
            mpe_channel,
            velocity,
            previous_note,
            should_sync_oscillator_inaccuracy
        );
    } else {
        voice.glide_to(
            time_offset,
            next_note_id,
            note,
            channel,
            mpe_channel,
            velocity,
            previous_note,
            should_sync_oscillator_inaccuracy
        );
    }
}


Midi::Channel Synth::map_mpe_channel(Midi::Channel const channel) const noexcept
{
    Byte const mpe = this->mpe_settings.get_value();

    if (mpe == MPE_OFF) {
        return PARAM_GLOBAL_MPE_CHANNEL;
    }

    MPEZoneDescriptor const& zone = MPE_ZONES[mpe];

    if (channel == zone.manager_channel) {
        return PARAM_GLOBAL_MPE_CHANNEL;
    }

    if (channel < zone.min_channel || channel > zone.max_channel) {
        return Midi::INVALID_CHANNEL;
    }

    if (mpe >= MPE_U15) {
        return channel + 1;
    }

    return channel;
}


void Synth::change_midi_controller(
    MidiController& midi_controller,
    Midi::Channel const mpe_channel,
    Seconds const time_offset,
    Number const new_value
) const noexcept {
    if (mpe_channel == PARAM_GLOBAL_MPE_CHANNEL) {
        midi_controller.change_all_channels(time_offset, new_value);
    } else {
        midi_controller.change(
            PARAM_GLOBAL_MPE_CHANNEL, time_offset, new_value
        );
        midi_controller.change(mpe_channel, time_offset, new_value);
    }
}


Number Synth::midi_byte_to_float(Midi::Byte const midi_byte) const noexcept
{
    return (Number)midi_byte * MIDI_BYTE_SCALE;
}


Number Synth::midi_word_to_float(Midi::Word const midi_word) const noexcept
{
    return (Number)midi_word * MIDI_WORD_SCALE;
}


void Synth::aftertouch(
        Seconds const time_offset,
        Midi::Channel const channel,
        Midi::Note const note,
        Midi::Byte const pressure
) noexcept {
    // if (midi_note_to_voice_assignments[channel][note] == INVALID_VOICE) {
        // return;
    // }

    // Integer const voice = midi_note_to_voice_assignments[channel][note];
}


void Synth::channel_pressure(
        Seconds const time_offset,
        Midi::Channel const channel,
        Midi::Byte const pressure
) noexcept {
    if (
            is_repeated_midi_controller_message(
                ControllerId::CHANNEL_PRESSURE, time_offset, channel, pressure
            )
    ) {
        return;
    }

    has_channel_pressure = true;

    Midi::Channel const mpe_channel = map_mpe_channel(channel);

    if (mpe_channel == Midi::INVALID_CHANNEL) {
        return;
    }

    change_midi_controller(
        channel_pressure_ctl,
        mpe_channel,
        time_offset,
        midi_byte_to_float(pressure)
    );
}


bool Synth::is_repeated_midi_controller_message(
        ControllerId const controller_id,
        Seconds const time_offset,
        Midi::Channel const channel,
        Midi::Word const value
) noexcept {
    /*
    By default, FL Studio 21 sends multiple clones of the same pitch bend event
    separately on all channels, but it's enough for JS80P to handle only one of
    those.
    */

    if (mpe_settings.get_value() != MPE_OFF) {
        return false;
    }

    MidiControllerMessage const message(time_offset, value);

    if (previous_controller_message[controller_id] == message) {
        return true;
    }

    previous_controller_message[controller_id] = message;

    return false;
}


void Synth::note_off(
        Seconds const time_offset,
        Midi::Channel const channel,
        Midi::Note const note,
        Midi::Byte const velocity
) noexcept {
    Midi::Channel const mpe_channel = map_mpe_channel(channel);

    if (mpe_channel == Midi::INVALID_CHANNEL) {
        return;
    }

    Integer const voice = midi_note_to_voice_assignments[channel][note];
    bool const was_note_stack_top = note_stack.is_top(channel, note);

    reset_voice_statuses();
    note_stack.remove(channel, note);

    if (voice == INVALID_VOICE) {
        update_voice_statuses();

        return;
    }

    Modulator* const modulator = modulators[voice];
    Carrier* const carrier = carriers[voice];
    bool const is_holding = this->is_holding();
    bool const is_monophonic = this->is_monophonic();

    if (is_sustain_pedal_on || is_holding) {
        if (is_monophonic || !is_retriggering()) {
            midi_note_to_voice_assignments[channel][note] = INVALID_VOICE;
        }

        update_voice_statuses();

        Integer note_id;

        if (modulator->is_on()) {
            note_id = modulator->get_note_id();
        } else {
            if (!carrier->is_on()) {
                return;
            }

            note_id = carrier->get_note_id();
        }

        if (is_polyphonic() || was_note_stack_top) {
            deferred_note_offs.push_back(
                DeferredNoteOff(
                    note_id, channel, mpe_channel, note, velocity, voice
                )
            );
        }

        return;
    }

    if (!is_retriggering()) {
        midi_note_to_voice_assignments[channel][note] = INVALID_VOICE;
    }

    Number const velocity_float = midi_byte_to_float(velocity);

    change_midi_controller(
        this->released_velocity, mpe_channel, time_offset, velocity_float
    );
    change_midi_controller(
        this->released_note, mpe_channel, time_offset, midi_byte_to_float(note)
    );

    if (is_monophonic && was_note_stack_top && !note_stack.is_empty()) {
        Number previous_velocity;
        Midi::Channel previous_channel;
        Midi::Note previous_note;

        note_stack.top(previous_channel, previous_note, previous_velocity);

        Midi::Channel const previous_mpe_channel = map_mpe_channel(
            previous_channel
        );

        if (JS80P_UNLIKELY(previous_mpe_channel == Midi::INVALID_CHANNEL)) {
            JS80P_ASSERT_NOT_REACHED();
            return;
        }

        note_on_monophonic(
            time_offset,
            previous_channel,
            previous_mpe_channel,
            previous_note,
            previous_velocity,
            false
        );

        update_voice_statuses();

        return;
    }

    modulator->note_off(
        time_offset, modulator->get_note_id(), note, velocity_float
    );
    carrier->note_off(
        time_offset, carrier->get_note_id(), note, velocity_float
    );

    update_voice_statuses();
}


void Synth::control_change(
        Seconds const time_offset,
        Midi::Channel const channel,
        Midi::Controller const controller,
        Midi::Byte const new_value
) noexcept {
    if (!is_supported_midi_controller(controller)) {
        return;
    }

    if (
            is_repeated_midi_controller_message(
                (ControllerId)controller, time_offset, channel, new_value
            )
    ) {
        return;
    }

    has_cc_74 = has_cc_74 || controller == Midi::SOUND_5;

    Midi::Channel const mpe_channel = map_mpe_channel(channel);

    if (mpe_channel == Midi::INVALID_CHANNEL) {
        return;
    }

    if (is_learning) {
        for (int i = 0; i != ParamId::PARAM_ID_COUNT; ++i) {
            if (controller_assignments[i].load() == ControllerId::MIDI_LEARN) {
                handle_assign_controller((ParamId)i, controller);
            }
        }

        is_learning = false;
    }

    change_midi_controller(
        *midi_controllers_rw[controller],
        mpe_channel,
        time_offset,
        midi_byte_to_float(new_value)
    );

    if (controller == Midi::SUSTAIN_PEDAL) {
        if (new_value < 64) {
            sustain_off(time_offset);
        } else {
            sustain_on(time_offset);
        }
    }
}


void Synth::sustain_on(Seconds const time_offset) noexcept
{
    if (is_ignoring_sustain_pedal()) {
        return;
    }

    is_sustain_pedal_on = true;
}


void Synth::sustain_off(Seconds const time_offset) noexcept
{
    if (is_ignoring_sustain_pedal()) {
        return;
    }

    is_sustain_pedal_on = false;
    release_held_notes(time_offset);
}


void Synth::release_held_notes(Seconds const time_offset) noexcept
{
    bool const is_polyphonic = this->is_polyphonic();

    if (is_polyphonic || note_stack.is_empty()) {
        std::vector<DeferredNoteOff>::const_iterator it;

        for (
                it = deferred_note_offs.begin();
                it != deferred_note_offs.end();
                ++it
        ) {
            DeferredNoteOff const& deferred_note_off = *it;
            Integer const voice = deferred_note_off.get_voice();

            if (JS80P_UNLIKELY(voice == INVALID_VOICE)) {
                /* This should never happen, but safety first! */
                JS80P_ASSERT_NOT_REACHED();
                continue;
            }

            Integer const note_id = deferred_note_off.get_note_id();
            Midi::Note const note = deferred_note_off.get_note();
            Midi::Channel const mpe_channel = (
                deferred_note_off.get_mpe_channel()
            );
            Number const velocity = midi_byte_to_float(
                deferred_note_off.get_velocity()
            );

            change_midi_controller(
                this->released_velocity, mpe_channel, time_offset, velocity
            );
            change_midi_controller(
                this->released_note,
                mpe_channel,
                time_offset,
                midi_byte_to_float(note)
            );

            modulators[voice]->note_off(time_offset, note_id, note, velocity);
            carriers[voice]->note_off(time_offset, note_id, note, velocity);
        }
    } else {
        JS80P_ASSERT(!is_polyphonic);

        std::vector<DeferredNoteOff>::const_iterator it;

        for (
                it = deferred_note_offs.begin();
                it != deferred_note_offs.end();
                ++it
        ) {
            DeferredNoteOff const& deferred_note_off = *it;
            Integer const note_id = deferred_note_off.get_note_id();
            Midi::Channel const mpe_channel = (
                deferred_note_off.get_mpe_channel()
            );

            bool const modulator_playing = (
                modulators[0]->get_note_id() == note_id
            );
            bool const carrier_playing = carriers[0]->get_note_id() == note_id;

            if (modulator_playing || carrier_playing) {
                Number velocity;
                Number previous_velocity;
                Midi::Note note;
                Midi::Note previous_note;
                Midi::Channel previous_channel;

                if (modulator_playing) {
                    velocity = modulators[0]->get_velocity();
                    note = modulators[0]->get_note();
                } else {
                    velocity = carriers[0]->get_velocity();
                    note = carriers[0]->get_note();
                }

                change_midi_controller(
                    this->released_velocity, mpe_channel, time_offset, velocity
                );
                change_midi_controller(
                    this->released_note,
                    mpe_channel,
                    time_offset,
                    midi_byte_to_float(note)
                );

                note_stack.top(
                    previous_channel, previous_note, previous_velocity
                );

                Midi::Channel const previous_mpe_channel = map_mpe_channel(
                    previous_channel
                );

                if (
                        JS80P_UNLIKELY(
                            previous_mpe_channel == Midi::INVALID_CHANNEL
                        )
                ) {
                    JS80P_ASSERT_NOT_REACHED();
                    continue;
                }

                note_on_monophonic(
                    time_offset,
                    previous_channel,
                    previous_mpe_channel,
                    previous_note,
                    previous_velocity,
                    false
                );
            }
        }
    }

    deferred_note_offs.clear();
}


bool Synth::is_supported_midi_controller(
        Midi::Controller const controller
) noexcept {
    if ((Integer)controller >= MIDI_CONTROLLERS) {
        return false;
    }

    return supported_midi_controllers[controller];
}


bool Synth::is_controller_polyphonic(ControllerId const controller_id) noexcept
{
    return (
        (
            controller_id >= ControllerId::ENVELOPE_1
            && controller_id <= ControllerId::ENVELOPE_6
        )
        || (
            controller_id >= ControllerId::ENVELOPE_7
            && controller_id <= ControllerId::ENVELOPE_12
        )
    );
}


Number Synth::calculate_inaccuracy_seed(Integer const voice) noexcept
{
    constexpr Number scale = 1.0 / (Number)POLYPHONY;

    return OscillatorInaccuracy::calculate_new_inaccuracy(
        scale * (Number)voice
    );
}


void Synth::pitch_wheel_change(
        Seconds const time_offset,
        Midi::Channel const channel,
        Midi::Word const new_value
) noexcept {
    if (
            is_repeated_midi_controller_message(
                ControllerId::PITCH_WHEEL, time_offset, channel, new_value
            )
    ) {
        return;
    }

    Midi::Channel const mpe_channel = map_mpe_channel(channel);

    if (mpe_channel == Midi::INVALID_CHANNEL) {
        return;
    }

    change_midi_controller(
        pitch_wheel, mpe_channel, time_offset, midi_word_to_float(new_value)
    );
}


void Synth::all_sound_off(
        Seconds const time_offset,
        Midi::Channel const channel
) noexcept {
    suspend();
    resume();
}


void Synth::reset_all_controllers(
        Seconds const time_offset,
        Midi::Channel const channel
) noexcept {
}


void Synth::all_notes_off(
        Seconds const time_offset,
        Midi::Channel const channel
) noexcept {
    for (Integer voice = 0; voice != POLYPHONY; ++voice) {
        Modulator* const modulator = modulators[voice];

        if (modulator->is_on()) {
            modulator->note_off(
                time_offset,
                modulator->get_note_id(),
                modulator->get_note(),
                0.0
            );
        }

        Carrier* const carrier = carriers[voice];

        if (carrier->is_on()) {
            carrier->note_off(
                0.0, carrier->get_note_id(), carrier->get_note(), 0.0
            );
        }
    }

    clear_note_stack();
    clear_midi_note_to_voice_assignments();
}


void Synth::mono_mode_on(
        Seconds const time_offset,
        Midi::Channel const channel
) noexcept {
    note_handling.set_value(
        note_handling.get_value() & (~NOTE_HANDLING_MASK_POLY_OR_RETRIG)
    );
    handle_refresh_param(ParamId::NH);
}


void Synth::mono_mode_off(
        Seconds const time_offset,
        Midi::Channel const channel
) noexcept {
    note_handling.set_value(
        note_handling.get_value() | NOTE_HANDLING_MASK_POLYPHONIC
    );
    handle_refresh_param(ParamId::NH);
}


Number Synth::get_midi_controller_value(
        ControllerId const controller_id,
        Midi::Channel const channel
) const noexcept {
    Midi::Channel mpe_channel = map_mpe_channel(channel);

    if (mpe_channel == Midi::INVALID_CHANNEL) {
        mpe_channel = PARAM_GLOBAL_MPE_CHANNEL;
    }

    switch (controller_id) {
        case ControllerId::PITCH_WHEEL:
            return pitch_wheel.get_value(mpe_channel);

        case ControllerId::CHANNEL_PRESSURE:
            return channel_pressure_ctl.get_value(mpe_channel);

        default:
            if (is_supported_midi_controller((Midi::Controller)controller_id)) {
                return midi_controllers_rw[controller_id]->get_value(
                    mpe_channel
                );
            }

            break;
    }

    return 0.0;
}


Sample const* const* Synth::generate_samples(
        Integer const round,
        Integer const sample_count,
        Sample const* const* const input
) noexcept {
    bus.set_input(input);

    return SignalProducer::produce<Synth>(*this, round, sample_count);
}


void Synth::push_message(
        MessageType const type,
        ParamId const param_id,
        Number const number_param,
        Byte const byte_param
) noexcept {
    Message message(type, param_id, number_param, byte_param);

    push_message(message);
}


void Synth::push_message(Message const& message) noexcept
{
    messages.push(message);
}


std::string const& Synth::get_param_name(ParamId const param_id) const noexcept
{
    return param_names_by_id[param_id];
}


Synth::ParamId Synth::get_param_id(std::string const& name) const noexcept
{
    return param_id_hash_table.lookup(name);
}


#ifdef JS80P_ASSERTIONS
void Synth::get_param_id_hash_table_statistics(
        Integer& max_collisions,
        Number& avg_collisions,
        Number& avg_bucket_size
) const noexcept {
    param_id_hash_table.get_statistics(
        max_collisions, avg_collisions, avg_bucket_size
    );
}
#endif


Number Synth::get_param_ratio_atomic(ParamId const param_id) const noexcept
{
    return param_ratios[param_id].load();
}


Number Synth::get_param_default_ratio(ParamId const param_id) const noexcept
{
    size_t const index = (size_t)param_id;
    ParamType const type = find_param_type(param_id);

    switch (type) {
        case ParamType::SAMPLE_EVALUATED_FLOAT:
            return sample_evaluated_float_params[index]->get_default_ratio();

        case ParamType::BLOCK_EVALUATED_FLOAT:
            return block_evaluated_float_params[index]->get_default_ratio();

        case ParamType::BYTE:
            return byte_params[index]->get_default_ratio();

        default:
            JS80P_ASSERT_NOT_REACHED();
            return 0.0;
    }
}


Number Synth::discrete_param_value_to_ratio(
        ParamId const param_id,
        Byte const value
) const noexcept {
    size_t const index = (size_t)param_id;
    ParamType const type = find_param_type(param_id);

    if (type != ParamType::BYTE) {
        return 0.0;
    }

    ByteParam const* param = (ByteParam const*)byte_params[index];

    JS80P_ASSERT(param != NULL);

    /*
    Param::value_to_ratio() sacrifices bounds check for performance, so we're
    doing it here.
    */

    if (JS80P_UNLIKELY(value < param->get_min_value())) {
        return 0.0;
    }

    if (JS80P_UNLIKELY(value > param->get_max_value())) {
        return 1.0;
    }

    return param->value_to_ratio(value);
}


bool Synth::is_discrete_param(ParamId const param_id) const noexcept
{
    return (
        JS80P_LIKELY(param_id < ParamId::PARAM_ID_COUNT) &&
        byte_params[(size_t)param_id] != NULL
    );
}


Number Synth::get_param_max_value(ParamId const param_id) const noexcept
{
    size_t const index = (size_t)param_id;
    ParamType const type = find_param_type(param_id);

    switch (type) {
        case ParamType::SAMPLE_EVALUATED_FLOAT:
            return sample_evaluated_float_params[index]->get_max_value();

        case ParamType::BLOCK_EVALUATED_FLOAT:
            return block_evaluated_float_params[index]->get_max_value();

        case ParamType::BYTE:
            return byte_params[index]->get_max_value();

        default:
            JS80P_ASSERT_NOT_REACHED();
            return 0.0;
    }
}


#ifdef JS80P_ASSERTIONS
Number Synth::get_param_value(ParamId const param_id) const noexcept
{
    size_t const index = (size_t)param_id;
    ParamType const type = find_param_type(param_id);

    switch (type) {
        case ParamType::SAMPLE_EVALUATED_FLOAT:
            return sample_evaluated_float_params[index]->get_value();

        case ParamType::BLOCK_EVALUATED_FLOAT:
            return block_evaluated_float_params[index]->get_value();

        case ParamType::BYTE:
            return (Number)byte_params[index]->get_value();

        default:
            JS80P_ASSERT_NOT_REACHED();
            return 0.0;
    }
}
#endif


Number Synth::float_param_ratio_to_display_value(
        ParamId const param_id,
        Number const ratio
) const noexcept {
    size_t const index = (size_t)param_id;
    ParamType const type = find_param_type(param_id);

    switch (type) {
        case ParamType::SAMPLE_EVALUATED_FLOAT:
            return sample_evaluated_float_params[index]->ratio_to_value(ratio);

        case ParamType::BLOCK_EVALUATED_FLOAT:
            return block_evaluated_float_params[index]->ratio_to_value(ratio);

        default:
            JS80P_ASSERT_NOT_REACHED();
            return 0.0;
    }
}


Byte Synth::byte_param_ratio_to_display_value(
        ParamId const param_id,
        Number const ratio
) const noexcept {
    size_t const index = (size_t)param_id;
    ParamType const type = find_param_type(param_id);

    switch (type) {
        case ParamType::BYTE:
            return byte_params[index]->ratio_to_value(ratio);

        default:
            JS80P_ASSERT_NOT_REACHED();
            return 0;
    }
}


Synth::ControllerId Synth::get_param_controller_id_atomic(
        ParamId const param_id
) const noexcept {
    return (ControllerId)controller_assignments[param_id].load();
}


void Synth::update_param_states() noexcept
{
    for (int i = 0; i != ParamId::PARAM_ID_COUNT; ++i) {
        handle_refresh_param((ParamId)i);
    }
}


Sample const* const* Synth::initialize_rendering(
        Integer const round,
        Integer const sample_count
) noexcept {
    process_messages();

    Byte const note_handling = this->note_handling.get_value();

    if (note_handling != previous_note_handling) {
        previous_note_handling = note_handling;

        suspend();
        resume();
    }

    samples_since_gc += sample_count;

    if (samples_since_gc > samples_between_gc) {
        if (is_polyphonic() && is_retriggering()) {
            garbage_collect_voices<true>();
        } else {
            garbage_collect_voices<false>();
        }

        samples_since_gc = 0;
    }

    raw_output = SignalProducer::produce< Effects::Effects<Bus> >(
        effects, round, sample_count
    );

    FloatParamS* const* const sample_evaluated_float_params = (
        this->sample_evaluated_float_params
    );
    FloatParamB* const* const block_evaluated_float_params = (
        this->block_evaluated_float_params
    );

    for (int i = 0; i != (int)ParamId::EV3V; ++i) {
        if (sample_evaluated_float_params[i] != NULL) {
            FloatParamS::produce_if_not_constant(
                *sample_evaluated_float_params[i], round, sample_count
            );
        } else if (block_evaluated_float_params[i] != NULL) {
            FloatParamB::produce_if_not_constant(
                *block_evaluated_float_params[i], round, sample_count
            );
        }
    }

    for (Byte i = 0; i != Constants::LFOS; ++i) {
        lfos_rw[i]->skip_round(round, sample_count);
    }

    effects.tape_params.skip_round_for_lfos(round, sample_count);
    effects.chorus.skip_round_for_lfos(round, sample_count);

    clear_midi_controllers();

    return NULL;
}


template<bool is_retriggering_>
void Synth::garbage_collect_voices() noexcept
{
    Modulator* const* const modulators = this->modulators;
    Carrier* const* const carriers = this->carriers;

    for (Integer voice = 0; voice != POLYPHONY; ++voice) {
        Midi::Channel channel;
        Midi::Note note;

        Modulator* const modulator = modulators[voice];
        bool modulator_decayed = modulator->has_decayed_before_note_off();

        if (modulator_decayed) {
            note = modulator->get_note();
            channel = modulator->get_channel();
            modulator->cancel_note();
        } else if constexpr (is_retriggering_) {
            modulator_decayed = !modulator->is_on();

            if (modulator_decayed) {
                note = modulator->get_note();
                channel = modulator->get_channel();
            }
        }

        Carrier* const carrier = carriers[voice];
        bool carrier_decayed = carrier->has_decayed_before_note_off();

        if (carrier_decayed) {
            note = carrier->get_note();
            channel = carrier->get_channel();
            carrier->cancel_note();
        } else if constexpr (is_retriggering_) {
            carrier_decayed = !carrier->is_on();

            if (carrier_decayed) {
                note = carrier->get_note();
                channel = carrier->get_channel();
            }
        }

        if (modulator_decayed && carrier_decayed) {
            Integer const assigned = (
                midi_note_to_voice_assignments[channel][note]
            );

            /*
            The note's key might have been released and triggered again while
            the sustain pedal was engaged. If that's the case, then it is
            assigned to a different voice which was free at the time. If so, we
            don't want to de-assign that other voice.
            */

            if (voice == assigned) {
                midi_note_to_voice_assignments[channel][note] = INVALID_VOICE;
            }
        }
    }
}


void Synth::process_messages() noexcept
{
    SPSCQueue<Message>::SizeType const message_count = messages.length();

    for (SPSCQueue<Message>::SizeType i = 0; i != message_count; ++i) {
        Message message;

        if (messages.pop(message)) {
            process_message(message);
        }
    }

    bool const was_holding = is_holding_;
    is_holding_ = is_holding();

    if (was_holding && !(is_holding_ || is_sustain_pedal_on)) {
        release_held_notes(0.0);
    }
}


void Synth::process_message(
        MessageType const type,
        ParamId const param_id,
        Number const number_param,
        Byte const byte_param
) noexcept {
    Message message(type, param_id, number_param, byte_param);

    process_message(message);
}


void Synth::process_message(Message const& message) noexcept
{
    switch (message.type) {
        case MessageType::SET_PARAM:
            handle_set_param(message.param_id, message.number_param);
            is_dirty_ = true;
            break;

        case MessageType::SET_PARAM_SMOOTHLY:
            handle_set_param_smoothly(message.param_id, message.number_param);
            is_dirty_ = true;
            break;

        case MessageType::ASSIGN_CONTROLLER:
            handle_assign_controller(message.param_id, message.byte_param);
            is_dirty_ = true;
            break;

        case MessageType::REFRESH_PARAM:
            handle_refresh_param(message.param_id);
            break;

        case MessageType::CLEAR:
            handle_clear();
            is_dirty_ = true;
            break;

        case MessageType::CLEAR_DIRTY_FLAG:
            is_dirty_ = false;
            break;

        case MessageType::RANDOMIZE:
            handle_randomize();
            is_dirty_ = true;
            break;

        default:
            break;
    }
}


void Synth::handle_set_param(
        ParamId const param_id,
        Number const ratio
) noexcept {
    size_t const index = (size_t)param_id;
    ParamType const type = find_param_type(param_id);

    switch (type) {
        case ParamType::SAMPLE_EVALUATED_FLOAT:
            sample_evaluated_float_params[index]->cancel_events();
            sample_evaluated_float_params[index]->set_ratio(ratio);
            break;

        case ParamType::BLOCK_EVALUATED_FLOAT:
            block_evaluated_float_params[index]->set_ratio(ratio);
            break;

        case ParamType::BYTE:
            byte_params[index]->set_ratio(ratio);

            if (param_id == ParamId::MPEST) {
                all_notes_off(0.0, 0);
            } else {
                ToggleParamAffectedParams::const_iterator affected = (
                    toggle_param_affected_params.find(param_id)
                );

                if (affected != toggle_param_affected_params.end()) {
                    ParamIds::const_iterator it;

                    for (
                            it = affected->second.begin();
                            it != affected->second.end();
                            ++it
                    ) {
                        handle_refresh_param(*it);
                    }
                }
            }

            break;

        default:
            JS80P_ASSERT_NOT_REACHED();
            break;
    }

    handle_refresh_param(param_id);
}


void Synth::handle_set_param_smoothly(
        ParamId const param_id,
        Number const ratio
) noexcept {
    size_t const index = (size_t)param_id;
    ParamType const type = find_param_type(param_id);

    switch (type) {
        case ParamType::SAMPLE_EVALUATED_FLOAT: {
            FloatParamS& param = *sample_evaluated_float_params[index];

            param.cancel_events();
            param.schedule_linear_ramp(0.0125, param.ratio_to_value(ratio));
            param_ratios[param_id].store(ratio);

            break;
        }

        case ParamType::BLOCK_EVALUATED_FLOAT:
            block_evaluated_float_params[index]->set_ratio(ratio);
            handle_refresh_param(param_id);
            break;

        case ParamType::BYTE:
            byte_params[index]->set_ratio(ratio);

            if (param_id == ParamId::MPEST) {
                all_notes_off(0.0, 0);
            }

            handle_refresh_param(param_id);
            break;

        default:
            JS80P_ASSERT_NOT_REACHED();
            break;
    }
}


void Synth::handle_assign_controller(
        ParamId const param_id,
        Byte const controller_id
) noexcept {
    ControllerId const ctl_id = (ControllerId)controller_id;
    size_t const index = (size_t)param_id;
    ParamType const type = find_param_type(param_id);
    bool is_assigned = false;

    if (!may_be_controllable(param_id, type)) {
        return;
    }

    switch (type) {
        case ParamType::SAMPLE_EVALUATED_FLOAT:
            is_assigned = assign_controller<FloatParamS>(
                *sample_evaluated_float_params[index], ctl_id
            );
            break;

        case ParamType::BLOCK_EVALUATED_FLOAT:
            is_assigned = assign_controller<FloatParamB>(
                *block_evaluated_float_params[index], ctl_id
            );
            break;

        case ParamType::BYTE:
            is_assigned = assign_controller_to_byte_param(param_id, ctl_id);
            break;

        default:
            JS80P_ASSERT_NOT_REACHED();
            break;
    }

    if (!is_assigned) {
        return;
    }

    controller_assignments[param_id].store(controller_id);

    if ((ControllerId)controller_id == ControllerId::MIDI_LEARN) {
        is_learning = true;
    }
}


bool Synth::may_be_controllable(
        ParamId const param_id,
        ParamType const type
) const noexcept {
    switch (type) {
        case ParamType::OTHER:
        case ParamType::INVALID_PARAM_TYPE:
            return false;

        case ParamType::BYTE:
            /*
            The assign_controller_to_byte_param() method ignores those that are
            not intended to be controlled.
            */
            return true;

        default:
            break;
    }

    switch (param_id) {
        case ParamId::MF1FIA:
        case ParamId::MF1QIA:
        case ParamId::MF2FIA:
        case ParamId::MF2QIA:
        case ParamId::CF1FIA:
        case ParamId::CF1QIA:
        case ParamId::CF2FIA:
        case ParamId::CF2QIA:
        case ParamId::M1MID:
        case ParamId::M2MID:
        case ParamId::M3MID:
        case ParamId::M4MID:
        case ParamId::M5MID:
        case ParamId::M6MID:
        case ParamId::M7MID:
        case ParamId::M8MID:
        case ParamId::M9MID:
        case ParamId::M10MID:
        case ParamId::M11MID:
        case ParamId::M12MID:
        case ParamId::M13MID:
        case ParamId::M14MID:
        case ParamId::M15MID:
        case ParamId::M16MID:
        case ParamId::M17MID:
        case ParamId::M18MID:
        case ParamId::M19MID:
        case ParamId::M20MID:
        case ParamId::M21MID:
        case ParamId::M22MID:
        case ParamId::M23MID:
        case ParamId::M24MID:
        case ParamId::M25MID:
        case ParamId::M26MID:
        case ParamId::M27MID:
        case ParamId::M28MID:
        case ParamId::M29MID:
        case ParamId::M30MID:
        case ParamId::N1TIN:
        case ParamId::N1VIN:
        case ParamId::N2TIN:
        case ParamId::N2VIN:
        case ParamId::N3TIN:
        case ParamId::N3VIN:
        case ParamId::N4TIN:
        case ParamId::N4VIN:
        case ParamId::N5TIN:
        case ParamId::N5VIN:
        case ParamId::N6TIN:
        case ParamId::N6VIN:
        case ParamId::N7TIN:
        case ParamId::N7VIN:
        case ParamId::N8TIN:
        case ParamId::N8VIN:
        case ParamId::N9TIN:
        case ParamId::N9VIN:
        case ParamId::N10TIN:
        case ParamId::N10VIN:
        case ParamId::N11TIN:
        case ParamId::N11VIN:
        case ParamId::N12TIN:
        case ParamId::N12VIN:
            return false;

        default:
            return true;
    }
}


void Synth::handle_refresh_param(ParamId const param_id) noexcept
{
    param_ratios[param_id].store(get_param_ratio(param_id));
}


void Synth::handle_clear() noexcept
{
    constexpr Byte no_controller = (Byte)ControllerId::NONE;

    suspend();
    resume();

    for (int i = 0; i != ParamId::PARAM_ID_COUNT; ++i) {
        ParamId const param_id = (ParamId)i;

        handle_assign_controller(param_id, no_controller);

        if (
                param_id != ParamId::MTUN
                && param_id != ParamId::CTUN
                && param_id != ParamId::MPEST
        ) {
            handle_set_param(param_id, get_param_default_ratio(param_id));
        }
    }

    previous_note_handling = note_handling.get_value();
}


void Synth::handle_randomize() noexcept
{
    Integer const random_seed = (
        samples_since_gc
        ^ next_note_id
        ^ ((Integer)previous_note * next_voice)
        ^ this->cached_round
        ^ (Integer)(rng.random() * 71993.0)
    );

    RandomPatchGenerator random_patch_generator(
        *this, random_seed, has_cc_74, has_channel_pressure
    );

    random_patch_generator.generate();
}


bool Synth::assign_controller_to_byte_param(
        ParamId const param_id,
        ControllerId const controller_id
) noexcept {
    MidiController* midi_controller = NULL;
    Macro* macro = NULL;
    bool is_assigned = false;
    bool is_special = false;

    switch (controller_id) {
        case NONE: is_special = true; break;

        case PITCH_WHEEL: midi_controller = &pitch_wheel; break;

        case TRIGGERED_NOTE: midi_controller = &triggered_note; break;
        case TRIGGERED_VELOCITY: midi_controller = &triggered_velocity; break;

        case MACRO_1: macro = macros[0]; break;
        case MACRO_2: macro = macros[1]; break;
        case MACRO_3: macro = macros[2]; break;
        case MACRO_4: macro = macros[3]; break;
        case MACRO_5: macro = macros[4]; break;
        case MACRO_6: macro = macros[5]; break;
        case MACRO_7: macro = macros[6]; break;
        case MACRO_8: macro = macros[7]; break;
        case MACRO_9: macro = macros[8]; break;
        case MACRO_10: macro = macros[9]; break;

        case LFO_1:
        case LFO_2:
        case LFO_3:
        case LFO_4:
        case LFO_5:
        case LFO_6:
        case LFO_7:
        case LFO_8:
            break;

        case ENVELOPE_1:
        case ENVELOPE_2:
        case ENVELOPE_3:
        case ENVELOPE_4:
        case ENVELOPE_5:
        case ENVELOPE_6:
            break;

        case CHANNEL_PRESSURE: break;

        case MIDI_LEARN: is_special = true; break;

        case MACRO_11: macro = macros[10]; break;
        case MACRO_12: macro = macros[11]; break;
        case MACRO_13: macro = macros[12]; break;
        case MACRO_14: macro = macros[13]; break;
        case MACRO_15: macro = macros[14]; break;
        case MACRO_16: macro = macros[15]; break;
        case MACRO_17: macro = macros[16]; break;
        case MACRO_18: macro = macros[17]; break;
        case MACRO_19: macro = macros[18]; break;
        case MACRO_20: macro = macros[19]; break;

        case OSC_1_PEAK: midi_controller = &osc_1_peak; break;
        case OSC_2_PEAK: midi_controller = &osc_2_peak; break;
        case VOL_1_PEAK: midi_controller = &vol_1_peak; break;
        case VOL_2_PEAK: midi_controller = &vol_2_peak; break;
        case VOL_3_PEAK: midi_controller = &vol_3_peak; break;

        case ENVELOPE_7:
        case ENVELOPE_8:
        case ENVELOPE_9:
        case ENVELOPE_10:
        case ENVELOPE_11:
        case ENVELOPE_12:
            break;

        case RELEASED_NOTE: midi_controller = &released_note; break;
        case RELEASED_VELOCITY: midi_controller = &released_velocity; break;

        case MACRO_21: macro = macros[20]; break;
        case MACRO_22: macro = macros[21]; break;
        case MACRO_23: macro = macros[22]; break;
        case MACRO_24: macro = macros[23]; break;
        case MACRO_25: macro = macros[24]; break;
        case MACRO_26: macro = macros[25]; break;
        case MACRO_27: macro = macros[26]; break;
        case MACRO_28: macro = macros[27]; break;
        case MACRO_29: macro = macros[28]; break;
        case MACRO_30: macro = macros[29]; break;

        default: {
            if (is_supported_midi_controller(controller_id)) {
                midi_controller = midi_controllers[controller_id];
            }

            break;
        }
    }

    switch (param_id) {
        case ParamId::MODE:
            mode.set_midi_controller(midi_controller);
            mode.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::MWFM:
            modulator_params.waveform.set_midi_controller(midi_controller);
            modulator_params.waveform.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::CWFM:
            carrier_params.waveform.set_midi_controller(midi_controller);
            carrier_params.waveform.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::MF1TYP:
            modulator_params.filter_1_type.set_midi_controller(midi_controller);
            modulator_params.filter_1_type.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::MF2TYP:
            modulator_params.filter_2_type.set_midi_controller(midi_controller);
            modulator_params.filter_2_type.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::CF1TYP:
            carrier_params.filter_1_type.set_midi_controller(midi_controller);
            carrier_params.filter_1_type.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::CF2TYP:
            carrier_params.filter_2_type.set_midi_controller(midi_controller);
            carrier_params.filter_2_type.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::EF1TYP:
            effects.filter_1_type.set_midi_controller(midi_controller);
            effects.filter_1_type.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::EF2TYP:
            effects.filter_2_type.set_midi_controller(midi_controller);
            effects.filter_2_type.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::L1WAV:
            lfos_rw[0]->waveform.set_midi_controller(midi_controller);
            lfos_rw[0]->waveform.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::L2WAV:
            lfos_rw[1]->waveform.set_midi_controller(midi_controller);
            lfos_rw[1]->waveform.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::L3WAV:
            lfos_rw[2]->waveform.set_midi_controller(midi_controller);
            lfos_rw[2]->waveform.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::L4WAV:
            lfos_rw[3]->waveform.set_midi_controller(midi_controller);
            lfos_rw[3]->waveform.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::L5WAV:
            lfos_rw[4]->waveform.set_midi_controller(midi_controller);
            lfos_rw[4]->waveform.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::L6WAV:
            lfos_rw[5]->waveform.set_midi_controller(midi_controller);
            lfos_rw[5]->waveform.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::L7WAV:
            lfos_rw[6]->waveform.set_midi_controller(midi_controller);
            lfos_rw[6]->waveform.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::L8WAV:
            lfos_rw[7]->waveform.set_midi_controller(midi_controller);
            lfos_rw[7]->waveform.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::ERTYP:
            effects.reverb.type.set_midi_controller(midi_controller);
            effects.reverb.type.set_macro(macro);
            is_assigned = true;
            break;

        case ParamId::ECTYP:
            effects.chorus.type.set_midi_controller(midi_controller);
            effects.chorus.type.set_macro(macro);
            is_assigned = true;
            break;

        default:
            break;
    }

    return (
        is_assigned && (is_special || midi_controller != NULL || macro != NULL)
    );
}


template<class FloatParamClass>
bool Synth::assign_controller(
        FloatParamClass& param,
        ControllerId const controller_id
) noexcept {
    param.set_midi_controller(NULL);
    param.set_macro(NULL);
    param.set_envelope(NULL);
    param.set_lfo(NULL);

    switch (controller_id) {
        case NONE: return true;

        case PITCH_WHEEL: param.set_midi_controller(&pitch_wheel); return true;

        case TRIGGERED_NOTE:
            param.set_midi_controller(&triggered_note);
            return true;

        case TRIGGERED_VELOCITY:
            param.set_midi_controller(&triggered_velocity);
            return true;

        case MACRO_1: param.set_macro(macros[0]); return true;
        case MACRO_2: param.set_macro(macros[1]); return true;
        case MACRO_3: param.set_macro(macros[2]); return true;
        case MACRO_4: param.set_macro(macros[3]); return true;
        case MACRO_5: param.set_macro(macros[4]); return true;
        case MACRO_6: param.set_macro(macros[5]); return true;
        case MACRO_7: param.set_macro(macros[6]); return true;
        case MACRO_8: param.set_macro(macros[7]); return true;
        case MACRO_9: param.set_macro(macros[8]); return true;
        case MACRO_10: param.set_macro(macros[9]); return true;

        case LFO_1: param.set_lfo(lfos_rw[0]); return true;
        case LFO_2: param.set_lfo(lfos_rw[1]); return true;
        case LFO_3: param.set_lfo(lfos_rw[2]); return true;
        case LFO_4: param.set_lfo(lfos_rw[3]); return true;
        case LFO_5: param.set_lfo(lfos_rw[4]); return true;
        case LFO_6: param.set_lfo(lfos_rw[5]); return true;
        case LFO_7: param.set_lfo(lfos_rw[6]); return true;
        case LFO_8: param.set_lfo(lfos_rw[7]); return true;

        case ENVELOPE_1: param.set_envelope(envelopes[0]); return true;
        case ENVELOPE_2: param.set_envelope(envelopes[1]); return true;
        case ENVELOPE_3: param.set_envelope(envelopes[2]); return true;
        case ENVELOPE_4: param.set_envelope(envelopes[3]); return true;
        case ENVELOPE_5: param.set_envelope(envelopes[4]); return true;
        case ENVELOPE_6: param.set_envelope(envelopes[5]); return true;

        case CHANNEL_PRESSURE:
            param.set_midi_controller(&channel_pressure_ctl);
            return true;

        case MIDI_LEARN: return true;

        case MACRO_11: param.set_macro(macros[10]); return true;
        case MACRO_12: param.set_macro(macros[11]); return true;
        case MACRO_13: param.set_macro(macros[12]); return true;
        case MACRO_14: param.set_macro(macros[13]); return true;
        case MACRO_15: param.set_macro(macros[14]); return true;
        case MACRO_16: param.set_macro(macros[15]); return true;
        case MACRO_17: param.set_macro(macros[16]); return true;
        case MACRO_18: param.set_macro(macros[17]); return true;
        case MACRO_19: param.set_macro(macros[18]); return true;
        case MACRO_20: param.set_macro(macros[19]); return true;

        case OSC_1_PEAK: param.set_midi_controller(&osc_1_peak); return true;
        case OSC_2_PEAK: param.set_midi_controller(&osc_2_peak); return true;
        case VOL_1_PEAK: param.set_midi_controller(&vol_1_peak); return true;
        case VOL_2_PEAK: param.set_midi_controller(&vol_2_peak); return true;
        case VOL_3_PEAK: param.set_midi_controller(&vol_3_peak); return true;

        case ENVELOPE_7: param.set_envelope(envelopes[6]); return true;
        case ENVELOPE_8: param.set_envelope(envelopes[7]); return true;
        case ENVELOPE_9: param.set_envelope(envelopes[8]); return true;
        case ENVELOPE_10: param.set_envelope(envelopes[9]); return true;
        case ENVELOPE_11: param.set_envelope(envelopes[10]); return true;
        case ENVELOPE_12: param.set_envelope(envelopes[11]); return true;

        case RELEASED_NOTE:
            param.set_midi_controller(&released_note);
            return true;

        case RELEASED_VELOCITY:
            param.set_midi_controller(&released_velocity);
            return true;

        case MACRO_21: param.set_macro(macros[20]); return true;
        case MACRO_22: param.set_macro(macros[21]); return true;
        case MACRO_23: param.set_macro(macros[22]); return true;
        case MACRO_24: param.set_macro(macros[23]); return true;
        case MACRO_25: param.set_macro(macros[24]); return true;
        case MACRO_26: param.set_macro(macros[25]); return true;
        case MACRO_27: param.set_macro(macros[26]); return true;
        case MACRO_28: param.set_macro(macros[27]); return true;
        case MACRO_29: param.set_macro(macros[28]); return true;
        case MACRO_30: param.set_macro(macros[29]); return true;

        default: {
            if (is_supported_midi_controller(controller_id)) {
                param.set_midi_controller(midi_controllers_rw[controller_id]);

                return true;
            }

            return false;
        }
    }
}


Number Synth::get_param_ratio(ParamId const param_id) const noexcept
{
    size_t const index = (size_t)param_id;
    ParamType const type = find_param_type(param_id);

    switch (type) {
        case ParamType::SAMPLE_EVALUATED_FLOAT:
            return sample_evaluated_float_params[index]->get_ratio();

        case ParamType::BLOCK_EVALUATED_FLOAT:
            return block_evaluated_float_params[index]->get_ratio();

        case ParamType::BYTE:
            return byte_params[index]->get_ratio();

        default:
            JS80P_ASSERT_NOT_REACHED();
            return 0.0;
    }
}


void Synth::clear_midi_controllers() noexcept
{
    pitch_wheel.clear();
    triggered_note.clear();
    released_note.clear();
    triggered_velocity.clear();
    released_velocity.clear();
    channel_pressure_ctl.clear();
    osc_1_peak.clear();
    osc_2_peak.clear();
    vol_1_peak.clear();
    vol_2_peak.clear();
    vol_3_peak.clear();

    for (Integer i = 0; i != MIDI_CONTROLLERS; ++i) {
        if (midi_controllers_rw[i] != NULL) {
            midi_controllers_rw[i]->clear();
        }
    }
}


void Synth::clear_midi_note_to_voice_assignments() noexcept
{
    for (Midi::Channel channel = 0; channel != Midi::CHANNELS; ++channel) {
        for (Midi::Note note = 0; note != Midi::NOTES; ++note) {
            midi_note_to_voice_assignments[channel][note] = INVALID_VOICE;
        }
    }
}


void Synth::clear_sustain() noexcept
{
    is_sustain_pedal_on = false;
    deferred_note_offs.clear();
}


void Synth::clear_note_stack() noexcept
{
    note_stack.clear();

    for (Integer v = 0; v != POLYPHONY; ++v) {
        modulators[v]->clear_status();
        carriers[v]->clear_status();
    }
}


void Synth::reset_voice_statuses() noexcept
{
    if (note_stack.is_empty()) {
        return;
    }

    Midi::Channel channel;
    Midi::Note note;

    note_stack.top(channel, note);
    clear_voice_status(channel, note);

    note_stack.oldest(channel, note);
    clear_voice_status(channel, note);

    note_stack.lowest(channel, note);
    clear_voice_status(channel, note);

    note_stack.highest(channel, note);
    clear_voice_status(channel, note);
}


void Synth::clear_voice_status(
        Midi::Channel const channel,
        Midi::Note const note
) noexcept
{
    Integer const voice = midi_note_to_voice_assignments[channel][note];

    if (voice != INVALID_VOICE) {
        modulators[voice]->clear_status();
        carriers[voice]->clear_status();
    }
}


void Synth::update_voice_statuses() noexcept
{
    if (note_stack.is_empty()) {
        return;
    }

    Midi::Channel channel;
    Midi::Note note;

    note_stack.top(channel, note);
    set_voice_status_flag(channel, note, Constants::VOICE_STATUS_LAST);

    note_stack.oldest(channel, note);
    set_voice_status_flag(channel, note, Constants::VOICE_STATUS_OLDEST);

    note_stack.lowest(channel, note);
    set_voice_status_flag(channel, note, Constants::VOICE_STATUS_LOWEST);

    note_stack.highest(channel, note);
    set_voice_status_flag(channel, note, Constants::VOICE_STATUS_HIGHEST);
}


void Synth::set_voice_status_flag(
        Midi::Channel const channel,
        Midi::Note const note,
        Byte const flag
) noexcept {
    Integer const voice = midi_note_to_voice_assignments[channel][note];

    if (voice != INVALID_VOICE) {
        modulators[voice]->set_status_flag(flag);
        carriers[voice]->set_status_flag(flag);
    }
}


void Synth::render(
        Integer const round,
        Integer const first_sample_index,
        Integer const end_sample_index,
        Sample** const buffer
) noexcept {
    Integer const channels = this->channels;
    Sample const* const* const raw_output = this->raw_output;

    for (Integer c = 0; c != channels; ++c) {
        Sample* const out = buffer[c];
        Sample const* const raw = raw_output[c];

        for (Integer i = first_sample_index; i != end_sample_index; ++i) {
            /*
            Normal synth configurations should stay below 0 dB; if we happen to
            produce samples way outside the [-1, +1] range, it most probably
            means filter misconfiguration, which is likely to blow up even
            further. Some plugin hosts are known to automatically turn off
            plugins which produce extremely loud signals, so in order to avoid
            that happening to us, we are forcing digital clipping here at
            around 9 dB.
            */
            out[i] = Math::clamp(raw[i], -2.8, 2.8);
        }
    }
}


void Synth::finalize_rendering(
        Integer const round,
        Integer const sample_count
) noexcept {
    Seconds const sampling_period = this->sampling_period;

    Sample peak;
    Integer peak_index;

    if (osc_1_peak.is_assigned()) {
        bus.find_modulators_peak(sample_count, peak, peak_index);
        osc_1_peak_tracker.update(
            peak, peak_index, sample_count, sampling_period
        );
        osc_1_peak.change_all_channels(
            0.0, std::min(1.0, osc_1_peak_tracker.get_peak())
        );
    }

    if (osc_2_peak.is_assigned()) {
        bus.find_carriers_peak(sample_count, peak, peak_index);
        osc_2_peak_tracker.update(
            peak, peak_index, sample_count, sampling_period
        );
        osc_2_peak.change_all_channels(
            0.0, std::min(1.0, osc_2_peak_tracker.get_peak())
        );
    }

    if (vol_1_peak.is_assigned()) {
        effects.volume_1.find_input_peak(round, sample_count, peak, peak_index);
        vol_1_peak_tracker.update(
            peak, peak_index, sample_count, sampling_period
        );
        vol_1_peak.change_all_channels(
            0.0, std::min(1.0, vol_1_peak_tracker.get_peak())
        );
    }

    if (vol_2_peak.is_assigned()) {
        effects.volume_2.find_input_peak(round, sample_count, peak, peak_index);
        vol_2_peak_tracker.update(
            peak, peak_index, sample_count, sampling_period
        );
        vol_2_peak.change_all_channels(
            0.0, std::min(1.0, vol_2_peak_tracker.get_peak())
        );
    }

    if (vol_3_peak.is_assigned()) {
        effects.volume_3.find_input_peak(round, sample_count, peak, peak_index);
        vol_3_peak_tracker.update(
            peak, peak_index, sample_count, sampling_period
        );
        vol_3_peak.change_all_channels(
            0.0, std::min(1.0, vol_3_peak_tracker.get_peak())
        );
    }

    active_voices_count.store((Integer)bus.get_active_voices_count());

    tape_state.store(effects.tape_params.state);
}


std::string const Synth::to_string(Integer const n) const noexcept
{
    std::ostringstream s;

    s << n;

    return s.str();
}


Synth::Message::Message() noexcept
    : type(MessageType::INVALID_MESSAGE_TYPE),
    param_id(ParamId::INVALID_PARAM_ID),
    number_param(0.0),
    byte_param(0)
{
}


Synth::Message::Message(
        MessageType const type,
        ParamId const param_id,
        Number const number_param,
        Byte const byte_param
) noexcept
    : type(type),
    param_id(param_id),
    number_param(number_param),
    byte_param(byte_param)
{
}


Synth::Bus::Bus(
        Integer const channels,
        Modulator* const* const modulators,
        Modulator::Params const& modulator_params,
        Carrier* const* const carriers,
        Carrier::Params const& carrier_params,
        Integer const polyphony,
        FloatParamS& modulator_add_volume,
        FloatParamS& input_volume
) noexcept
    : SignalProducer(channels, 0),
    polyphony(polyphony),
    modulators(modulators),
    carriers(carriers),
    modulator_params(modulator_params),
    carrier_params(carrier_params),
    input(NULL),
    active_voices_count(0),
    modulator_add_volume(modulator_add_volume),
    input_volume(input_volume),
    modulators_buffer(NULL),
    carriers_buffer(NULL)
{
    allocate_buffers();
}


Synth::Bus::~Bus() noexcept
{
    free_buffers();
}


void Synth::Bus::allocate_buffers() noexcept
{
    modulators_buffer = allocate_buffer();
    carriers_buffer = allocate_buffer();
}


void Synth::Bus::free_buffers() noexcept
{
    modulators_buffer = free_buffer(modulators_buffer);
    carriers_buffer = free_buffer(carriers_buffer);
}


void Synth::Bus::set_block_size(Integer const new_block_size) noexcept
{
    if (new_block_size != this->block_size) {
        SignalProducer::set_block_size(new_block_size);

        reallocate_buffers();
    }
}


void Synth::Bus::set_input(Sample const* const* const input) noexcept
{
    this->input = input;
}


void Synth::Bus::find_modulators_peak(
        Integer const sample_count,
        Sample& peak,
        Integer& peak_index
) noexcept {
    SignalProducer::find_peak(
        modulators_buffer, this->channels, sample_count, peak, peak_index
    );
}


void Synth::Bus::find_carriers_peak(
        Integer const sample_count,
        Sample& peak,
        Integer& peak_index
) noexcept {
    SignalProducer::find_peak(
        carriers_buffer, this->channels, sample_count, peak, peak_index
    );
}


void Synth::Bus::collect_active_notes(
        NoteTunings& note_tunings,
        Integer& note_tunings_count
) const noexcept {
    Modulator const* const* const modulators = this->modulators;
    Carrier const* const* const carriers = this->carriers;
    Integer i = 0;

    for (Integer v = 0; v != polyphony; ++v) {
        if (!modulators[v]->is_released() && modulators[v]->is_on()) {
            note_tunings[i] = NoteTuning(
                modulators[v]->get_channel(), modulators[v]->get_note()
            );
            ++i;
        } else if (!carriers[v]->is_released() && carriers[v]->is_on()) {
            note_tunings[i] = NoteTuning(
                carriers[v]->get_channel(), carriers[v]->get_note()
            );
            ++i;
        }
    }

    note_tunings_count = i;
}


size_t Synth::Bus::get_active_voices_count() const noexcept
{
    return active_voices_count;
}


void Synth::Bus::reallocate_buffers() noexcept
{
    free_buffers();
    allocate_buffers();
}


Sample const* const* Synth::Bus::initialize_rendering(
        Integer const round,
        Integer const sample_count
) noexcept {
    collect_active_voices();

    if (modulator_add_volume.is_polyphonic()) {
        modulator_add_volume_buffer = NULL;
    } else {
        modulator_add_volume_buffer = FloatParamS::produce_if_not_constant(
            modulator_add_volume, round, sample_count
        );
    }

    input_volume_buffer = FloatParamS::produce_if_not_constant(
        input_volume, round, sample_count
    );

    render_silence(round, 0, sample_count, modulators_buffer);
    render_silence(round, 0, sample_count, carriers_buffer);
    render_silence(round, 0, sample_count, buffer);

    if (
            Synth::should_sync_oscillator_inaccuracy(
                modulator_params, carrier_params
            )
        ) {
        if (
                Synth::should_sync_oscillator_instability(
                    modulator_params, carrier_params
                )
        ) {
            render_voices<Modulator, true, true>(
                active_modulators,
                active_modulators_count,
                modulator_params,
                round,
                sample_count
            );
            render_voices<Carrier, true, true>(
                active_carriers,
                active_carriers_count,
                carrier_params,
                round,
                sample_count
            );
        } else {
            render_voices<Modulator, true, false>(
                active_modulators,
                active_modulators_count,
                modulator_params,
                round,
                sample_count
            );
            render_voices<Carrier, true, false>(
                active_carriers,
                active_carriers_count,
                carrier_params,
                round,
                sample_count
            );
        }
    } else {
        if (
                Synth::should_sync_oscillator_instability(
                    modulator_params, carrier_params
                )
        ) {
            render_voices<Modulator, false, true>(
                active_modulators,
                active_modulators_count,
                modulator_params,
                round,
                sample_count
            );
            render_voices<Carrier, false, true>(
                active_carriers,
                active_carriers_count,
                carrier_params,
                round,
                sample_count
            );
        } else {
            render_voices<Modulator, false, false>(
                active_modulators,
                active_modulators_count,
                modulator_params,
                round,
                sample_count
            );
            render_voices<Carrier, false, false>(
                active_carriers,
                active_carriers_count,
                carrier_params,
                round,
                sample_count
            );
        }
    }

    if (
            active_modulators_count == 0
            && active_carriers_count == 0
            && (
                JS80P_UNLIKELY(input == NULL)
                || is_silent(input, sample_count, channels)
            )
    ) {
        mark_round_as_silent(round);

        return buffer;
    }

    return NULL;
}


void Synth::Bus::collect_active_voices() noexcept
{
    Modulator* const* const modulators = this->modulators;
    Carrier* const* const carriers = this->carriers;

    active_modulators_count = 0;
    active_carriers_count = 0;
    active_voices_count = 0;

    for (Integer v = 0; v != polyphony; ++v) {
        bool const is_modulator_on = modulators[v]->is_on();

        if (is_modulator_on) {
            active_modulators[active_modulators_count] = modulators[v];
            ++active_modulators_count;
        }

        bool const is_carrier_on = carriers[v]->is_on();

        if (is_carrier_on) {
            active_carriers[active_carriers_count] = carriers[v];
            ++active_carriers_count;
        }

        if (is_modulator_on || is_carrier_on) {
            ++active_voices_count;
        }
    }
}


template<
        class VoiceClass,
        bool should_sync_oscillator_inaccuracy,
        bool should_sync_oscillator_instability
>
void Synth::Bus::render_voices(
        VoiceClass* const (&voices)[POLYPHONY],
        size_t const voices_count,
        typename VoiceClass::Params const& params,
        Integer const round,
        Integer const sample_count
) noexcept {
    if (voices_count > 0) {
        /*
        Rendering oscillators together seems to be more cache-friendly. Cannot
        group modulators and carriers though, because when there is actual
        modulation, then rendering carrier oscillators would trigger rendering
        the whole signal chain of the corresponding modulator.
        */

        Byte const tuning = params.tuning.get_value();

        if (
                tuning == VoiceClass::TUNING_MTS_ESP_CONTINUOUS
        ) {
            for (size_t v = 0; v != voices_count; ++v) {
                VoiceClass& voice = *voices[v];

                voice.template update_note_frequency_for_continuous_mts_esp<
                    should_sync_oscillator_inaccuracy,
                    should_sync_oscillator_instability
                >(round);
            }
        }

        if (params.oscillator_instability.get_value() != 0) {
            for (size_t v = 0; v != voices_count; ++v) {
                VoiceClass& voice = *voices[v];

                voice.template update_unstable_note_frequency<
                    should_sync_oscillator_instability
                >(round);
            }
        }

        for (size_t v = 0; v != voices_count; ++v) {
            voices[v]->render_oscillator(round, sample_count);
        }

        for (size_t v = 0; v != voices_count; ++v) {
            SignalProducer::produce<VoiceClass>(
                *voices[v], round, sample_count
            );
        }
    }
}


void Synth::Bus::render(
        Integer const round,
        Integer const first_sample_index,
        Integer const end_sample_index,
        Sample** const buffer
) noexcept {
    mix_modulators_with_additive_volume(
        round, first_sample_index, end_sample_index
    );
    mix_carriers(round, first_sample_index, end_sample_index);

    if (JS80P_LIKELY(input != NULL)) {
        if (input_volume_buffer == NULL) {
            render<ParamValueWrapper>(
                ParamValueWrapper(input_volume.get_value()),
                round,
                first_sample_index,
                end_sample_index,
                buffer
            );
        } else {
            render<ParamValueBufferWrapper>(
                ParamValueBufferWrapper(input_volume_buffer),
                round,
                first_sample_index,
                end_sample_index,
                buffer
            );
        }
    } else {
        Integer const channels = this->channels;

        for (Integer c = 0; c != channels; ++c) {
            Sample const* const mods_channel = modulators_buffer[c];
            Sample const* const cars_channel = carriers_buffer[c];
            Sample* const out_channel = buffer[c];

            for (Integer i = first_sample_index; i != end_sample_index; ++i) {
                out_channel[i] = mods_channel[i] + cars_channel[i];
            }
        }
    }
}


template<class InputVolumeBufferClass>
void Synth::Bus::render(
        InputVolumeBufferClass const& input_volume,
        Integer const round,
        Integer const first_sample_index,
        Integer const end_sample_index,
        Sample** const buffer
) const noexcept {
    Integer const channels = this->channels;

    for (Integer c = 0; c != channels; ++c) {
        Sample const* const in_channel = input[c];
        Sample const* const mods_channel = modulators_buffer[c];
        Sample const* const cars_channel = carriers_buffer[c];
        Sample* const out_channel = buffer[c];

        for (Integer i = first_sample_index; i != end_sample_index; ++i) {
            out_channel[i] = (
                in_channel[i] * input_volume[i]
                + mods_channel[i]
                + cars_channel[i]
            );
        }
    }
}


void Synth::Bus::mix_modulators_with_additive_volume(
        Integer const round,
        Integer const first_sample_index,
        Integer const end_sample_index
) noexcept {
    if (modulator_add_volume.is_polyphonic()) {
        mix_modulators(round, first_sample_index, end_sample_index);

        return;
    }

    if (modulator_add_volume_buffer == NULL) {
        Sample const modulator_add_volume_value = (
            modulator_add_volume.get_value()
        );

        if (modulator_add_volume_value <= MODULATOR_VOLUME_THRESHOLD) {
            return;
        }

        Integer const channels = this->channels;

        mix_modulators(round, first_sample_index, end_sample_index);

        for (Integer c = 0; c != channels; ++c) {
            Sample* const mods_channel = modulators_buffer[c];

            for (Integer i = first_sample_index; i != end_sample_index; ++i) {
                mods_channel[i] *= modulator_add_volume_value;
            }
        }
    } else {
        Integer const channels = this->channels;

        mix_modulators(round, first_sample_index, end_sample_index);

        for (Integer c = 0; c != channels; ++c) {
            Sample* const mods_channel = modulators_buffer[c];

            for (Integer i = first_sample_index; i != end_sample_index; ++i) {
                mods_channel[i] *= modulator_add_volume_buffer[i];
            }
        }
    }
}


void Synth::Bus::mix_modulators(
        Integer const round,
        Integer const first_sample_index,
        Integer const end_sample_index
) noexcept {
    Sample* const* const modulators_buffer = this->modulators_buffer;
    Integer const channels = this->channels;
    size_t const active_modulators_count = this->active_modulators_count;

    for (size_t v = 0; v != active_modulators_count; ++v) {
        /*
        Rendering was done during Synth::Bus::initialize_rendering(), we're
        just retrieving the cached buffer now.
        */
        Sample const* const* const modulator_output = (
            SignalProducer::produce<Modulator>(*active_modulators[v], round)
        );

        for (Integer c = 0; c != channels; ++c) {
            Sample* const mods_channel = modulators_buffer[c];
            Sample const* const mod_out_channel = modulator_output[c];

            for (Integer i = first_sample_index; i != end_sample_index; ++i) {
                mods_channel[i] += mod_out_channel[i];
            }
        }
    }
}


void Synth::Bus::mix_carriers(
        Integer const round,
        Integer const first_sample_index,
        Integer const end_sample_index
) noexcept {
    Sample* const* const carriers_buffer = this->carriers_buffer;
    Integer const channels = this->channels;
    size_t const active_carriers_count = this->active_carriers_count;

    for (size_t v = 0; v != active_carriers_count; ++v) {
        /*
        Rendering was done during Synth::Bus::initialize_rendering(), we're
        just retrieving the cached buffer now.
        */
        Sample const* const* const carrier_output = (
            SignalProducer::produce<Carrier>(*active_carriers[v], round)
        );

        for (Integer c = 0; c != channels; ++c) {
            Sample* const cars_channel = carriers_buffer[c];
            Sample const* const car_out_channel = carrier_output[c];

            for (Integer i = first_sample_index; i != end_sample_index; ++i) {
                cars_channel[i] += car_out_channel[i];
            }
        }
    }
}


Synth::ParamIdHashTable::ParamIdHashTable() noexcept
{
}


Synth::ParamIdHashTable::~ParamIdHashTable() noexcept
{
}


void Synth::ParamIdHashTable::add(
        std::string const& name,
        ParamId const param_id
) noexcept {
    Entry* root;
    Entry* parent;
    Entry* entry;

    lookup(name, &root, &parent, &entry);

    if (entry != NULL) {
        return;
    }

    if (parent != NULL) {
        parent->next = new Entry(name.c_str(), param_id);

        return;
    }

    root->set(name.c_str(), param_id);
}


void Synth::ParamIdHashTable::lookup(
        std::string const& name,
        Entry** root,
        Entry** parent,
        Entry** entry
) noexcept {
    char const* const name_ptr = name.c_str();
    Integer const hash = this->hash(name);
    *root = &entries[hash];

    *parent = NULL;

    if ((*root)->param_id == ParamId::INVALID_PARAM_ID) {
        *entry = NULL;

        return;
    }

    *entry = *root;

    while (strncmp((*entry)->name, name_ptr, Entry::NAME_SIZE) != 0) {
        *parent = *entry;
        *entry = (*entry)->next;

        if (*entry == NULL) {
            break;
        }
    }
}


Synth::ParamId Synth::ParamIdHashTable::lookup(std::string const& name) noexcept
{
    Entry* root;
    Entry* parent;
    Entry* entry;

    lookup(name, &root, &parent, &entry);

    return entry == NULL ? ParamId::INVALID_PARAM_ID : entry->param_id;
}


#ifdef JS80P_ASSERTIONS
void Synth::ParamIdHashTable::get_statistics(
        Integer& max_collisions,
        Number& avg_collisions,
        Number& avg_bucket_size
) const noexcept {
    Integer collisions_sum = 0;
    Integer collisions_count = 0;
    Integer bucket_size_sum = 0;
    Integer bucket_count = 0;

    max_collisions = 0;

    for (Integer i = 0; i != ENTRIES; ++i) {
        Entry const* entry = &entries[i];

        if (entry->param_id == ParamId::INVALID_PARAM_ID) {
            continue;
        }

        Integer collisions = 1;
        ++bucket_count;
        ++bucket_size_sum;
        entry = entry->next;

        while (entry != NULL) {
            ++collisions;
            ++bucket_size_sum;
            entry = entry->next;
        }

        if (collisions > 1) {
            collisions_sum += collisions;
            ++collisions_count;

            if (collisions > max_collisions) {
                max_collisions = collisions;
            }
        }
    }

    avg_collisions = (double)collisions_sum / (double)collisions_count;
    avg_bucket_size = (double)bucket_size_sum / (double)bucket_count;
}
#endif


/*
Inspiration from https://orlp.net/blog/worlds-smallest-hash-table/
*/
Integer Synth::ParamIdHashTable::hash(std::string const& name) noexcept
{
    /*
    We only care about the 36 characters which are used in param names: capital
    letters and numbers.
    */
    constexpr Integer alphabet_size = 36;
    constexpr char letter_offset = 'A' - 10;
    constexpr char number_offset = '0';

    char const* name_ptr = name.c_str();

    if (*name_ptr == '\x00') {
        return 0;
    }

    Integer i;
    Integer hash = 0;

    for (i = -1; *name_ptr != '\x00'; ++name_ptr) {
        char c = *name_ptr;

        if (c >= letter_offset) {
            c -= letter_offset;
        } else {
            c -= number_offset;
        }

        hash = hash * alphabet_size + c;

        if (++i == 4) {
            break;
        }
    }

    hash = (hash << 3) + i;

    if (hash < 0) {
        hash = -hash;
    }

    hash = (hash * MULTIPLIER >> SHIFT) & MASK;

    return hash;
}


Synth::ParamIdHashTable::Entry::Entry() noexcept : next(NULL)
{
    set("", ParamId::INVALID_PARAM_ID);
}


Synth::ParamIdHashTable::Entry::Entry(
        char const* const name,
        ParamId const param_id
) noexcept
    : next(NULL)
{
    set(name, param_id);
}


Synth::ParamIdHashTable::Entry::~Entry() noexcept
{
    if (next != NULL) {
        delete next;

        next = NULL;
    }
}


void Synth::ParamIdHashTable::Entry::set(
        char const* const name,
        ParamId const param_id
) noexcept {
    std::fill_n(this->name, NAME_SIZE, '\x00');
    strncpy(this->name, name, NAME_MAX_INDEX);
    this->param_id = param_id;
}


Synth::MidiControllerMessage::MidiControllerMessage()
    : time_offset(-999999.0),
    value(0)
{
}


Synth::MidiControllerMessage::MidiControllerMessage(
        Seconds const time_offset,
        Midi::Word const value
) : time_offset(time_offset),
    value(value)
{
}


bool Synth::MidiControllerMessage::operator==(
        MidiControllerMessage const& message
) const noexcept {
    return value == message.value && time_offset == message.time_offset;
}


Synth::DeferredNoteOff::DeferredNoteOff()
    : voice(INVALID_VOICE),
    note_id(0),
    channel(0),
    mpe_channel(PARAM_GLOBAL_MPE_CHANNEL),
    note(0),
    velocity(0)
{
}


Synth::DeferredNoteOff::DeferredNoteOff(
        Integer const note_id,
        Midi::Channel const channel,
        Midi::Channel const mpe_channel,
        Midi::Note const note,
        Midi::Byte const velocity,
        Integer const voice
) : voice(voice),
    note_id(note_id),
    channel(channel),
    mpe_channel(mpe_channel),
    note(note),
    velocity(velocity)
{
}


Integer Synth::DeferredNoteOff::get_note_id() const noexcept
{
    return note_id;
}


Midi::Channel Synth::DeferredNoteOff::get_channel() const noexcept
{
    return channel;
}


Midi::Channel Synth::DeferredNoteOff::get_mpe_channel() const noexcept
{
    return mpe_channel;
}


Midi::Note Synth::DeferredNoteOff::get_note() const noexcept
{
    return note;
}


Midi::Byte Synth::DeferredNoteOff::get_velocity() const noexcept
{
    return velocity;
}


Integer Synth::DeferredNoteOff::get_voice() const noexcept
{
    return voice;
}

}
