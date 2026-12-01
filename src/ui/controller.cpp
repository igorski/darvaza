/**
 * The MIT License (MIT)
 *
 * Copyright (c) 2020-2026 Igor Zinken - https://www.igorski.nl
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 * the Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */
#include "../calc.h"
#include "../paramids.h"
#include "controller.h"
#include "uimessagecontroller.h"

#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"

#include "base/source/fstring.h"
#include "base/source/fstreamer.h"

#include "vstgui/uidescription/delegationcontroller.h"

#include <stdio.h>
#include <math.h>

namespace Steinberg {
namespace Vst {

//------------------------------------------------------------------------
// PluginController Implementation
//------------------------------------------------------------------------
tresult PLUGIN_API PluginController::initialize( FUnknown* context )
{
    tresult result = EditControllerEx1::initialize( context );

    if ( result != kResultOk )
        return result;

    //--- Create Units-------------
    UnitInfo unitInfo;
    Unit* unit;

    // create root only if you want to use the programListId
    /*	unitInfo.id = kRootUnitId;	// always for Root Unit
    unitInfo.parentUnitId = kNoParentUnitId;	// always for Root Unit
    Steinberg::UString (unitInfo.name, USTRINGSIZE (unitInfo.name)).assign (USTRING ("Root"));
    unitInfo.programListId = kNoProgramListId;

    unit = new Unit (unitInfo);
    addUnitInfo (unit);*/

    // create a unit1
    unitInfo.id = 1;
    unitInfo.parentUnitId = kRootUnitId;    // attached to the root unit

    Steinberg::UString( unitInfo.name, USTRINGSIZE( unitInfo.name )).assign( USTRING( "Darvaza" ));

    unitInfo.programListId = kNoProgramListId;

    unit = new Unit( unitInfo );
    addUnit( unit );
    int32 unitId = unitInfo.id;

    // plugin controls

// --- AUTO-GENERATED START

    RangeParameter* oddSpeedParam = new RangeParameter(
        USTRING( "Odd channel speed" ), kOddSpeedId, USTRING( "steps" ),
        0.f, 1.f, 0.35f,
        0, ParameterInfo::kCanAutomate, unitId
    );
    parameters.addParameter( oddSpeedParam );

    RangeParameter* evenSpeedParam = new RangeParameter(
        USTRING( "Even channel speed" ), kEvenSpeedId, USTRING( "steps" ),
        0.f, 1.f, 1.f,
        0, ParameterInfo::kCanAutomate, unitId
    );
    parameters.addParameter( evenSpeedParam );

    parameters.addParameter(
        USTRING( "Link gates" ), 0, 1, 1, ParameterInfo::kCanAutomate, kLinkGatesId, unitId
    );

    RangeParameter* waveformParam = new RangeParameter(
        USTRING( "Door" ), kWaveformId, USTRING( "%" ),
        0.f, 1.f, 0.f,
        0, ParameterInfo::kCanAutomate, unitId
    );
    parameters.addParameter( waveformParam );

    RangeParameter* resampleRateParam = new RangeParameter(
        USTRING( "Regret" ), kResampleRateId, USTRING( "Hz" ),
        0.f, 1.f, 0.f,
        0, ParameterInfo::kCanAutomate, unitId
    );
    parameters.addParameter( resampleRateParam );

    RangeParameter* playbackRateParam = new RangeParameter(
        USTRING( "Sorrow" ), kPlaybackRateId, USTRING( "%" ),
        0.f, 1.f, 0.f,
        0, ParameterInfo::kCanAutomate, unitId
    );
    parameters.addParameter( playbackRateParam );

    parameters.addParameter(
        USTRING( "Dwell" ), 0, 1, 0, ParameterInfo::kCanAutomate, kReverbId, unitId
    );

    RangeParameter* harmonizeParam = new RangeParameter(
        USTRING( "Weep" ), kHarmonizeId, USTRING( "undefined" ),
        0, 1, 0,
        0, ParameterInfo::kCanAutomate, unitId
    );
    parameters.addParameter( harmonizeParam );

    parameters.addParameter(
        USTRING( "Recast" ), 0, 1, 0, ParameterInfo::kCanAutomate, kReverseId, unitId
    );

    RangeParameter* bitDepthParam = new RangeParameter(
        USTRING( "Torture" ), kBitDepthId, USTRING( "%" ),
        0.f, 1.f, 0.f,
        0, ParameterInfo::kCanAutomate, unitId
    );
    parameters.addParameter( bitDepthParam );

    RangeParameter* randomSpeedParam = new RangeParameter(
        USTRING( "Randomize closing speed" ), kRandomSpeedId, USTRING( "steps" ),
        0, 1, 0,
        0, ParameterInfo::kCanAutomate, unitId
    );
    parameters.addParameter( randomSpeedParam );

    RangeParameter* dryMixParam = new RangeParameter(
        USTRING( "Entry" ), kDryMixId, USTRING( "%" ),
        0.f, 1.f, 0.f,
        0, ParameterInfo::kCanAutomate, unitId
    );
    parameters.addParameter( dryMixParam );

// --- AUTO-GENERATED END

    // Bypass
	parameters.addParameter(
        STR16( "Bypass" ), nullptr, 1, 0, ParameterInfo::kCanAutomate | ParameterInfo::kIsBypass, kBypassId
    );

    // initialization

    String str( "Darvaza" );
    str.copyTo16( defaultMessageText, 0, 127 );

    return result;
}

//------------------------------------------------------------------------
tresult PLUGIN_API PluginController::terminate()
{
    return EditControllerEx1::terminate ();
}

//------------------------------------------------------------------------
tresult PLUGIN_API PluginController::setComponentState( IBStream* state )
{
    // we receive the current state of the component (processor part)
    if ( !state )
        return kResultFalse;

    IBStreamer streamer( state, kLittleEndian );

    float savedOddSpeed = 1.f;
    if ( streamer.readFloat( savedOddSpeed ) == false )
        return kResultFalse;
    setParamNormalized( kOddSpeedId, savedOddSpeed );

    float savedEvenSpeed = 1.f;
    if ( streamer.readFloat( savedEvenSpeed ) == false )
        return kResultFalse;
    setParamNormalized( kEvenSpeedId, savedEvenSpeed );

    float savedLinkGates = 1.f;
    if ( streamer.readFloat( savedLinkGates ) == false )
        return kResultFalse;
    setParamNormalized( kLinkGatesId, savedLinkGates );

    float savedWaveform = 1.f;
    if ( streamer.readFloat( savedWaveform ) == false )
        return kResultFalse;
    setParamNormalized( kWaveformId, savedWaveform );

    float savedResampleRate = 1.f;
    if ( streamer.readFloat( savedResampleRate ) == false )
        return kResultFalse;
    setParamNormalized( kResampleRateId, savedResampleRate );

    float savedPlaybackRate = 1.f;
    if ( streamer.readFloat( savedPlaybackRate ) == false )
        return kResultFalse;
    setParamNormalized( kPlaybackRateId, savedPlaybackRate );

    float savedReverb = 1.f;
    if ( streamer.readFloat( savedReverb ) == false )
        return kResultFalse;
    setParamNormalized( kReverbId, savedReverb );

    float savedHarmonize = 1.f;
    if ( streamer.readFloat( savedHarmonize ) == false )
        return kResultFalse;
    setParamNormalized( kHarmonizeId, savedHarmonize );

    float savedReverse = 1.f;
    if ( streamer.readFloat( savedReverse ) == false )
        return kResultFalse;
    setParamNormalized( kReverseId, savedReverse );

    float savedBitDepth = 1.f;
    if ( streamer.readFloat( savedBitDepth ) == false )
        return kResultFalse;
    setParamNormalized( kBitDepthId, savedBitDepth );

    float savedRandomSpeed = 1.f;
    if ( streamer.readFloat( savedRandomSpeed ) == false )
        return kResultFalse;
    setParamNormalized( kRandomSpeedId, savedRandomSpeed );

    float savedDryMix = 1.f;
    if ( streamer.readFloat( savedDryMix ) == false )
        return kResultFalse;
    setParamNormalized( kDryMixId, savedDryMix );

    int32 savedBypass = 0;
    if ( streamer.readInt32( savedBypass ) == false )
        return kResultFalse;
    setParamNormalized( kBypassId, savedBypass ? 1 : 0 );

    return kResultOk;
}

//------------------------------------------------------------------------
IPlugView* PLUGIN_API PluginController::createView( const char* name )
{
    // create the visual editor
    if ( name && strcmp( name, "editor" ) == 0 )
    {
        VST3Editor* view = new VST3Editor( this, "view", "plugin.uidesc" );
        return view;
    }
    return 0;
}

//------------------------------------------------------------------------
IController* PluginController::createSubController( UTF8StringPtr name,
                                                    const IUIDescription* /*description*/,
                                                    VST3Editor* /*editor*/ )
{
    if ( UTF8StringView( name ) == "MessageController" )
    {
        UIMessageController* controller = new UIMessageController( this );
        addUIMessageController( controller );
        return controller;
    }
    return nullptr;
}

//------------------------------------------------------------------------
tresult PLUGIN_API PluginController::setState( IBStream* state )
{
    IBStreamer streamer( state, kLittleEndian );

    int8 byteOrder;
	if ( streamer.readInt8( byteOrder ) == false )
		return kResultFalse;
	if ( streamer.readRaw( defaultMessageText, 128 * sizeof( TChar )) == false )
		return kResultFalse;

	// if the byteorder doesn't match, byte swap the text array ...
	if ( byteOrder != BYTEORDER ) {
		for ( int32 i = 0; i < 128; i++ ) {
			SWAP_16( defaultMessageText[ i ]);
		}
	}

	// update our editors
	for ( auto & uiMessageController : uiMessageControllers )
		uiMessageController->setMessageText( defaultMessageText );

	return kResultTrue;
}

//------------------------------------------------------------------------
tresult PLUGIN_API PluginController::getState( IBStream* state )
{
    // here we can save UI settings for example
	// as we save a Unicode string, we must know the byteorder when setState is called

	IBStreamer streamer( state, kLittleEndian );

	int8 byteOrder = BYTEORDER;
	if ( streamer.writeInt8( byteOrder ) == false )
		return kResultFalse;

	if ( streamer.writeRaw( defaultMessageText, 128 * sizeof( TChar )) == false )
		return kResultFalse;

	return kResultTrue;
}

//------------------------------------------------------------------------
tresult PluginController::receiveText( const char* text )
{
    // received from Component
    if ( text )
    {
        fprintf( stderr, "[PluginController] received: " );
        fprintf( stderr, "%s", text );
        fprintf( stderr, "\n" );
    }
    return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API PluginController::setParamNormalized( ParamID tag, ParamValue value )
{
    // called from host to update our parameters state
    tresult result = EditControllerEx1::setParamNormalized( tag, value );
    return result;
}

//------------------------------------------------------------------------
tresult PLUGIN_API PluginController::getParamStringByValue( ParamID tag, ParamValue valueNormalized, String128 string )
{
    char text[ 32 ];
    float tmpValue;

    // these controls are floating point values in 0 - 1 range, we can
    // simply read the normalized value which is in the same range
    switch ( tag )
    {

// --- AUTO-GENERATED GETPARAM START

        case kOddSpeedId:
            tmpValue = Igorski::Calc::gateSubdivision( valueNormalized );
            if ( tmpValue <= 0.5f ) {
                snprintf( text, sizeof( text ), "%.d measures", static_cast<int>( 1.f / tmpValue ));
            } else if ( tmpValue == 1.f ) {
                snprintf( text, sizeof( text ), "1 measure" );
            } else if ( tmpValue == 4.f ) {
                snprintf( text, sizeof( text ), "Quarter note" );
            } else if ( tmpValue == 8.f || tmpValue == 16.f ) {
                snprintf( text, sizeof( text ), "%.fth note", tmpValue );
            } else {
                snprintf( text, sizeof( text ), "1/%.f measure", tmpValue );
            }
            Steinberg::UString( string, 128 ).fromAscii( text );
            return kResultTrue;

        case kEvenSpeedId:
            tmpValue = Igorski::Calc::gateSubdivision( valueNormalized );
            if ( tmpValue <= 0.5f ) {
                snprintf( text, sizeof( text ), "%.d measures", static_cast<int>( 1.f / tmpValue ));
            } else if ( tmpValue == 1.f ) {
                snprintf( text, sizeof( text ), "1 measure" );
            } else if ( tmpValue == 4.f ) {
                snprintf( text, sizeof( text ), "Quarter note" );
            } else if ( tmpValue == 8.f || tmpValue == 16.f ) {
                snprintf( text, sizeof( text ), "%.fth note", tmpValue );
            } else {
                snprintf( text, sizeof( text ), "1/%.f measure", tmpValue );
            }
            Steinberg::UString( string, 128 ).fromAscii( text );
            return kResultTrue;

        case kLinkGatesId:
            snprintf( text, sizeof( text ), "%s", ( valueNormalized == 0 ) ? "Off" : "On" );
            Steinberg::UString( string, 128 ).fromAscii( text );
            return kResultTrue;

        case kWaveformId:
            if ( valueNormalized >= 0.75f ) {
                snprintf( text, sizeof( text ), "Square" );
            } else if ( valueNormalized >= 0.5f ) {
                snprintf( text, sizeof( text ), "Sawtooth" );
            } else if ( valueNormalized >= 0.25f) {
                snprintf( text, sizeof( text ), "Triangle" );
            } else {
                snprintf( text, sizeof( text ), "Sine" );
            }
            Steinberg::UString( string, 128 ).fromAscii( text );
            return kResultTrue;

        case kResampleRateId:
            snprintf(
                text, sizeof( text ), "%.2d Hz",
                static_cast<int>(
                    ( _sampleRate - Igorski::VST::MIN_SAMPLE_RATE ) * abs( valueNormalized - 1.f )
                ) + static_cast<int>( Igorski::VST::MIN_SAMPLE_RATE )
            );
            Steinberg::UString( string, 128 ).fromAscii( text );
            return kResultTrue;

        case kPlaybackRateId:
            snprintf(
                text, sizeof( text ), "%d %%",
                static_cast<int>(
                    std::round(
                        ( Igorski::VST::MIN_PLAYBACK_SPEED * 100.0 ) + ( 1.0 - valueNormalized )
                        * ( 100. - Igorski::VST::MIN_PLAYBACK_SPEED * 100.0 ))
                )
            );
            Steinberg::UString( string, 128 ).fromAscii( text );
            return kResultTrue;

        case kReverbId:
            snprintf( text, sizeof( text ), "%s", ( valueNormalized == 0 ) ? "Off" : "On" );
            Steinberg::UString( string, 128 ).fromAscii( text );
            return kResultTrue;

        case kHarmonizeId:
            snprintf( text, sizeof( text ), "%.2d %%", static_cast<int>( valueNormalized * 100.f ));
            Steinberg::UString( string, 128 ).fromAscii( text );
            return kResultTrue;

        case kReverseId:
            snprintf( text, sizeof( text ), "%s", ( valueNormalized == 0 ) ? "Off" : "On" );
            Steinberg::UString( string, 128 ).fromAscii( text );
            return kResultTrue;

        case kBitDepthId:
            snprintf( text, sizeof( text ), "%ld Bits", std::lround( 15.0 * ( 1.0 - valueNormalized )) + 1 );
            Steinberg::UString( string, 128 ).fromAscii( text );
            return kResultTrue;

        case kRandomSpeedId:
            tmpValue = Igorski::Calc::gateSubdivision( valueNormalized );
            if ( tmpValue <= 0.25f ) {
                snprintf( text, sizeof( text ), "Off" );
            } else if ( tmpValue <= 0.5f ) {
                snprintf( text, sizeof( text ), "%.d measures", static_cast<int>( 1.f / tmpValue ));
            } else if ( tmpValue == 1.f ) {
                snprintf( text, sizeof( text ), "1 measure" );
            } else if ( tmpValue == 4.f ) {
                snprintf( text, sizeof( text ), "Quarter note" );
            } else if ( tmpValue == 8.f || tmpValue == 16.f ) {
                snprintf( text, sizeof( text ), "%.fth note", tmpValue );
            } else {
                snprintf( text, sizeof( text ), "1/%.f measure", tmpValue );
            }
            Steinberg::UString( string, 128 ).fromAscii( text );
            return kResultTrue;

        case kDryMixId:
            snprintf( text, sizeof( text ), "%.2d %%", static_cast<int>( valueNormalized * 100.f ));
            Steinberg::UString( string, 128 ).fromAscii( text );
            return kResultTrue;

// --- AUTO-GENERATED GETPARAM END

        // everything else
        default:
            return EditControllerEx1::getParamStringByValue( tag, valueNormalized, string );
    }
}

//------------------------------------------------------------------------
tresult PLUGIN_API PluginController::getParamValueByString( ParamID tag, TChar* string, ParamValue& valueNormalized )
{
    switch ( tag )
    {
        case kResampleRateId:
        {
            Steinberg::UString wrapper (( TChar* ) string, -1 );
            double tmp = 0.0;
            if ( wrapper.scanFloat( tmp ))
            {
                tmp = std::clamp( static_cast<float>( tmp ), Igorski::VST::MIN_SAMPLE_RATE, _sampleRate );
                tmp = ( tmp - Igorski::VST::MIN_SAMPLE_RATE ) / ( _sampleRate - Igorski::VST::MIN_SAMPLE_RATE );
                
                // inverse, as a higher value means a lower sample rate and vice versa =)
                valueNormalized = 1.0f - static_cast<float>( tmp );

                return kResultTrue;
            }
            return kResultFalse;
        }
        case kBitDepthId:
        {
            Steinberg::UString wrapper (( TChar* ) string, -1 );
            int64 tmp = 0.0;
            if ( wrapper.scanInt( tmp ))
            {
                tmp = std::clamp( static_cast<float>( tmp ), 1.f, 16.f );

                // inverse, as a higher value means a lower bit rate and vice versa =)
                valueNormalized = ( 16.f - static_cast<float>( tmp )) / ( 16.f - 1.f );
                return kResultTrue;
            }
            return kResultFalse;
        }
        case kPlaybackRateId:
        {
            Steinberg::UString wrapper (( TChar* ) string, -1 );
            double tmp = 0.0;
            if ( wrapper.scanFloat( tmp ))
            {
                // clamp user input to valid 50% - 100% range
                tmp = std::clamp( static_cast<float>( tmp ), 50.f, 100.f );
                
                // inverse linear mapping: 100% = 0.0f, 50% = 1.0f
                valueNormalized = ( 100.f - static_cast<float>( tmp )) / ( 100.f - 50.f );
                return kResultTrue;
            }
            return kResultFalse;
        }
        case kHarmonizeId:
        case kDryMixId:
        {
            Steinberg::UString wrapper (( TChar* ) string, -1 );
            double tmp = 0.0;
            if ( wrapper.scanFloat( tmp ))
            {
                tmp /= 100;
                valueNormalized = fmax( 0.0, fmin( 1.0, tmp ));
                return kResultTrue;
            }
            return kResultFalse;
        }
    }
    return EditControllerEx1::getParamValueByString( tag, string, valueNormalized );
}

tresult PLUGIN_API PluginController::notify( Steinberg::Vst::IMessage* message )
{
    if ( !message ) {
        return Steinberg::kInvalidArgument;
    }
    if ( strcmp( message->getMessageID(), "setSampleRate" ) == 0 )
    {
        double rate = 0.0;
        if ( message->getAttributes()->getFloat( "sampleRate", rate ) == Steinberg::kResultTrue ) {
            this->_sampleRate = static_cast<float>( rate );
        }
        return Steinberg::kResultOk;
    }
    return Steinberg::Vst::EditController::notify( message );
}

//------------------------------------------------------------------------
void PluginController::addUIMessageController( UIMessageController* controller )
{
    uiMessageControllers.push_back( controller );
}

//------------------------------------------------------------------------
void PluginController::removeUIMessageController( UIMessageController* controller )
{
    UIMessageControllerList::const_iterator it = std::find(
        uiMessageControllers.begin(), uiMessageControllers.end (), controller
    );
    if ( it != uiMessageControllers.end())
        uiMessageControllers.erase( it );
}

//------------------------------------------------------------------------
void PluginController::setDefaultMessageText( String128 text )
{
    String tmp( text );
    tmp.copyTo16( defaultMessageText, 0, 127 );
}

//------------------------------------------------------------------------
TChar* PluginController::getDefaultMessageText()
{
    return defaultMessageText;
}

//------------------------------------------------------------------------
tresult PLUGIN_API PluginController::queryInterface( const char* iid, void** obj )
{
    QUERY_INTERFACE( iid, obj, IMidiMapping::iid, IMidiMapping );
    return EditControllerEx1::queryInterface( iid, obj );
}

//------------------------------------------------------------------------
tresult PLUGIN_API PluginController::getMidiControllerAssignment( int32 busIndex, int16 /*midiChannel*/,
    CtrlNumber midiControllerNumber, ParamID& tag )
{
    // we support for the Gain parameter all MIDI Channel but only first bus (there is only one!)
/*
    if ( busIndex == 0 && midiControllerNumber == kCtrlVolume )
    {
        tag = kDelayTimeId;
        return kResultTrue;
    }
*/
    return kResultFalse;
}

//------------------------------------------------------------------------
} // namespace Vst
} // namespace Steinberg
