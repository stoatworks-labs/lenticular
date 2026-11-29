#pragma once

#include <FFGLSDK.h>

//AFTER the SDK: this header names FFUInt32 and does not pull the SDK in
//itself, so an include placed above it fails with "unknown type name" errors
//that point at the About block rather than at the include order.
#include "StoatworksAboutParams.h"
#include "Lens.h"

#include <string>

/**
    Lenticular -- a printed lenticular sheet that shows one layer or the
    other, as an FFGL **mixer** for Resolume.

    A lenticular print is two pictures cut into thin strips and interleaved,
    with a sheet of cylindrical lenses on top, one lens per strip pair. Each
    lens focuses the eye onto one point of the print under it, and which
    strip that point is on depends on the angle the card is seen at. Tilt it
    and it flips. This models the lens and the print, and the flip, the
    ghost, the moire of a pitch mismatch, the sweep of a near viewer and the
    ridged, stepped look all fall out of it. See Lens.h and AGENTS.md.

    **This is the fleet's fourth FF_MIXER.** Read the mixer section of
    genlock's AGENTS.md before changing `ProcessOpenGL`: what is written
    there was measured, and several things the SDK's headers imply are not
    true.

    It is stateless: every frame is a pure function of the two inputs and
    the parameters. There is no clock, no buffer and nothing carried from
    one frame to the next, so there is nothing a resize could clear.
*/
class Lenticular : public CFFGLPlugin
{
public:
	Lenticular();

	//CFFGLPlugin
	FFResult InitGL( const FFGLViewportStruct* vp ) override;
	FFResult ProcessOpenGL( ProcessOpenGLStruct* pGL ) override;
	FFResult DeInitGL() override;

	FFResult SetFloatParameter( unsigned int index, float value ) override;
	float GetFloatParameter( unsigned int index ) override;

	/// Neither changes a pixel. They exist so that ONE session in front of
	/// Resolume leaves a log that says which host and which bundle.
	void SetHostInfo( const char* hostname, const char* version ) override;

	char* GetTextParameter( unsigned int index ) override;

	/// Declared only so the About line can accept its own default.
	/// instantiateGL pushes every declared default back through the setters
	/// and deletes the whole instance if one fails, and CFFGLPlugin's
	/// SetTextParameter is a stub that returns exactly that failure.
	FFResult SetTextParameter( unsigned int index, const char* value ) override;

	/// Optional, not required -- see genlock's AGENTS.md. A four-character
	/// label for a host with no room for "SW Lenticular".
	const char* GetShortName() override
	{
		return "Lent";
	}

	/// What the last rendered frame actually used, for the harness. A check
	/// that disagrees with the picture can then say WHICH side is wrong.
	const lenticular::lens::Setup& SetupForTest() const
	{
		return lastSetup;
	}

	/// The negative controls: a bitmask of lenticular::Fault, 0 in the
	/// shipped plugin, reachable only from here. Each one builds the wrong
	/// answer to a check into the real ProcessOpenGL or the real shader, so
	/// the check can be shown to reject the plugin's own wrong version.
	void SetFaultForTest( int mask )
	{
		fault = mask;
	}

	/// The mutation test: compile this fragment shader instead of the
	/// shipped one. Call before InitGL. Null restores the shipped text.
	void SetFragmentShaderForTest( const char* text )
	{
		fragmentOverride = text;
	}

	/// In the order the host shows them.
	///
	/// **Index 0 is the tilt, `Opacity`, because Arena hides it.** Resolume
	/// Arena does not show a mixer's FIRST parameter on its panel or over
	/// REST -- measured on genlock (Key Source), wipe (Aspect Comp), relay
	/// (Standard) and this plugin (Squeeze, in Arena 7.27.1) -- so whatever
	/// sits there cannot be set in Arena. It does not drive index 0 either:
	/// it drives the control NAMED Opacity, from the layer fader and from
	/// transitions, wherever that control sits, overriding writes to the
	/// mixer's own (wipe in Arena 7.29: Opacity at index 4 and at index 0 both
	/// ramped through a transition; a real control at index 0 stayed at its
	/// default). So Opacity is the one control Arena can hide at no cost. Up
	/// to 0.2.0 Squeeze sat here, as "a control whose default is right for
	/// ever", and Squeeze off could not be reached in Arena at all. The View
	/// group now leads, Print and Lens follow it; Arena keys saved values by
	/// name, so a saved composition keeps its look. `lntest --names` pins the
	/// order by literal id; `--host` plays a host that hides index 0 and
	/// drives Opacity by name. Only Arena can say what it actually hides.
	enum ParamID : FFUInt32
	{
		//View. FIRST: Arena hides index 0, and drives Opacity by name anyway.
		PT_OPACITY,///< the tilt: Arena binds it, by name, to the LAYER's opacity fader and to transitions
		PT_ANGLE_RANGE,
		PT_RIDGE_SHINE,
		PT_LIGHT_ANGLE,

		//Print
		PT_SQUEEZE,
		PT_INTERLEAVE_PITCH,
		PT_BLEED,

		//Lens
		PT_LENS_PITCH,
		PT_FOCAL_LENGTH,
		PT_FOCUS_SPOT,
		PT_DISTANCE,

		//About. Last in the enum so nothing before it ever moves.
		PT_ABOUT_FIRST,
		PT_COUNT = PT_ABOUT_FIRST + stoatworks::about::kParamCount
	};

private:
	ffglex::FFGLShader shader;
	ffglex::FFGLScreenQuad quad;

	lenticular::lens::Setup lastSetup;

	float params[ PT_COUNT ] = {};

	int fault                    = 0;
	const char* fragmentOverride = nullptr;

	//The host-session log: what reached the mixer. Nothing renders from it.
	unsigned long frames   = 0;
	int instance           = 0;
	int opacityLines       = 0;
	float loggedOpacity    = -1.0f;
	unsigned guardsLogged  = 0;
	void LogGuard( unsigned bit, const char* what );

	/// GetTextParameter hands the host a bare pointer, so the string has to
	/// outlive the call.
	std::string aboutText;
};
