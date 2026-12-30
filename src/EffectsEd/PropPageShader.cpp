#include "stdafx.h"
#include "PropPageShader.h"
#include "../src/universal/assertive.h"
int propPageShader_unreferenced; // original name unknown
#include "EffectsEdShared.h"

IMPLEMENT_DYNCREATE(PropPageShader, SegmentPropertyPage)

PropPageShader::PropPageShader()
	: SegmentPropertyPage(0xa3)
{
	m_setShaderTime = 0;
	startFrameMode = SFM_FIXED_FRAME;
	m_fixedFrame = 1;
	playRateMode = PRM_FIXED_FPS;
	m_fixedFps = 1.0f;
	loopMode = LM_FOREVER;
	m_loopTimes = 1.0f;
	m_hasShaders = false;
	m_hasSequence = false;
	SetMediaType(0);
}

PropPageShader::~PropPageShader()
{
}

void PropPageShader::ExchangePrimitive(bool save) // original name unknown
{
	PrimitiveTemplate *prim = m_prim;
	unsigned attributeFlags = prim->mAttributeFlags;
	unsigned spawnFlags = prim->mSpawnFlags;

	if (save)
	{
		m_prim->mAttributeFlags = (m_setShaderTime ? FX_SET_SHADER_TIME : 0) | (attributeFlags & ~FX_SET_SHADER_TIME);
		m_prim->mSpawnFlags = spawnFlags;
		m_prim->mSequenceStartFrameMode = startFrameMode;
		m_prim->mSequenceFixedFrameValue = m_fixedFrame;
		m_prim->mSequencePlayRateMode = playRateMode;
		m_prim->mSequenceFixedFpsValue = m_fixedFps;
		m_prim->mSequenceLoopMode = loopMode;
		m_prim->mSequenceLoopTimes = (int)m_loopTimes;
		SaveMediaHandles(&m_prim->mMediaHandles);
	}
	else
	{
		m_setShaderTime = (attributeFlags & FX_SET_SHADER_TIME) != 0;
		startFrameMode = prim->mSequenceStartFrameMode;
		m_fixedFrame = prim->mSequenceFixedFrameValue;
		playRateMode = prim->mSequencePlayRateMode;
		m_fixedFps = prim->mSequenceFixedFpsValue;
		loopMode = prim->mSequenceLoopMode;
		m_loopTimes = (float)prim->mSequenceLoopTimes;
		LoadMediaHandles(&prim->mMediaHandles);
	}
	SegmentPropertyPage::ExchangePrimitive(save);
}

BEGIN_MESSAGE_MAP(PropPageShader, SegmentPropertyPage)
	ON_BN_CLICKED(1040, OnControlChanged)
	ON_BN_CLICKED(1270, OnStartFrameFixed)
	ON_BN_CLICKED(1271, OnStartFrameRandom)
	ON_BN_CLICKED(1272, OnStartFrameIndexed)
	ON_EN_CHANGE(1274, OnChangeFixedFrame)
	ON_BN_CLICKED(1275, OnPlayRateFixed)
	ON_BN_CLICKED(1276, OnPlayRateSyncToLifetime)
	ON_EN_CHANGE(1277, OnChangeFixedFps)
	ON_BN_CLICKED(1279, OnLoopForever)
	ON_BN_CLICKED(1280, OnLoopTimes)
	ON_EN_CHANGE(1281, OnChangeLoopTimes)
END_MESSAGE_MAP()

void PropPageShader::EnableSequenceControls(bool enable) // original name unknown
{
	GetDlgItem(0x4f6)->EnableWindow(enable);
	GetDlgItem(0x4f7)->EnableWindow(enable);
	GetDlgItem(0x4f8)->EnableWindow(enable);
	GetDlgItem(0x4fa)->EnableWindow(enable);
	GetDlgItem(0x4fb)->EnableWindow(enable);
	GetDlgItem(0x4fc)->EnableWindow(enable);
	GetDlgItem(0x4fd)->EnableWindow(enable);
	GetDlgItem(0x4ff)->EnableWindow(enable);
	GetDlgItem(0x500)->EnableWindow(enable);
	GetDlgItem(0x501)->EnableWindow(enable);
}

void PropPageShader::SetStartFrameRadioGroup()
{
	if (startFrameMode == SFM_FIXED_FRAME)
		CheckStartFrame(true, false, false);
	else if (startFrameMode == SFM_RANDOM)
		CheckStartFrame(false, true, false);
	else if (startFrameMode == SFM_INDEXED)
		CheckStartFrame(false, false, true);
	else
#line 211
		assertFailMsg(0, "Unhandled case in PropPageShader::SetStartFrameRadioGroup");
}

void PropPageShader::CheckStartFrame(bool first, bool second, bool third) // original name unknown
{
	((CButton *)GetDlgItem(0x4f6))->SetCheck(first);
	((CButton *)GetDlgItem(0x4f7))->SetCheck(second);
	((CButton *)GetDlgItem(0x4f8))->SetCheck(third);
	GetDlgItem(0x4fa)->EnableWindow(first);
}

void PropPageShader::OnChangeFixedFrame() // original name unknown
{
	OnControlChanged();
}

void PropPageShader::SetPlayRateRadioGroup()
{
	if (playRateMode == PRM_FIXED_FPS)
		CheckPlayRate(true, false);
	else if (playRateMode == PRM_SYNC_TO_PARTICLE_LIFETIME)
		CheckPlayRate(false, true);
	else
#line 259
		assertFailMsg(0, "Unhandled case in PropPageShader::SetPlayRateRadioGroup");
}

void PropPageShader::CheckPlayRate(bool first, bool second) // original name unknown
{
	((CButton *)GetDlgItem(0x4fb))->SetCheck(first);
	((CButton *)GetDlgItem(0x4fc))->SetCheck(second);
	GetDlgItem(0x4fd)->EnableWindow(first);
}

void PropPageShader::OnChangeFixedFps() // original name unknown
{
	OnControlChanged();
}

void PropPageShader::GetStartFrameModeSelection()
{
	if (((CButton *)GetDlgItem(0x4f6))->GetCheck())
		startFrameMode = SFM_FIXED_FRAME;
	else if (((CButton *)GetDlgItem(0x4f7))->GetCheck())
		startFrameMode = SFM_RANDOM;
	else if (((CButton *)GetDlgItem(0x4f8))->GetCheck())
		startFrameMode = SFM_INDEXED;
	else
#line 301
		assertFailMsg(0, "Unhandled case in PropPageShader::GetStartFrameModeSelection()");

	assertMsg((this->startFrameMode >= 0), "(this->startFrameMode) = %i", this->startFrameMode);
	assertMsg((this->startFrameMode < SFM_MODE_COUNT), "(this->startFrameMode) = %i", this->startFrameMode);
}

void PropPageShader::GetPlayRateModeSelection()
{
	if (((CButton *)GetDlgItem(0x4fb))->GetCheck())
		playRateMode = PRM_FIXED_FPS;
	else if (((CButton *)GetDlgItem(0x4fc))->GetCheck())
		playRateMode = PRM_SYNC_TO_PARTICLE_LIFETIME;
	else
#line 315
		assertFailMsg(0, "Unhandled case in PropPageShader::GetPlayRateModeSelection()");

	assertMsg((this->playRateMode >= 0), "(this->playRateMode) = %i", this->playRateMode);
	assertMsg((this->playRateMode < PRM_MODE_COUNT), "(this->playRateMode) = %i", this->playRateMode);
}

void PropPageShader::GetLoopModeSelection()
{
	if (((CButton *)GetDlgItem(0x4ff))->GetCheck())
		loopMode = LM_FOREVER;
	else if (((CButton *)GetDlgItem(0x500))->GetCheck())
		loopMode = LM_TIMES;
	else
#line 329
		assertFailMsg(0, "Unhandled case in PropPageShader::GetLoopModeSelection()");

	assertMsg((this->loopMode >= 0), "(this->loopMode) = %i", this->loopMode);
	assertMsg((this->loopMode < LM_MODE_COUNT), "(this->loopMode) = %i", this->loopMode);
}

void PropPageShader::SetLoopRadioGroup()
{
	if (loopMode == LM_FOREVER)
		CheckLoop(true, false);
	else if (loopMode == LM_TIMES)
		CheckLoop(false, true);
	else
#line 343
		assertFailMsg(0, "Unhandled case in PropPageShader::SetLoopRadioGroup");
}

void PropPageShader::CheckLoop(bool first, bool second) // original name unknown
{
	((CButton *)GetDlgItem(0x4ff))->SetCheck(first);
	((CButton *)GetDlgItem(0x500))->SetCheck(second);
	GetDlgItem(0x501)->EnableWindow(second);
}

void PropPageShader::OnChangeLoopTimes() // original name unknown
{
	OnControlChanged();
}

void PropPageShader::DoDataExchange(CDataExchange *pDX)
{
	SegmentPropertyPage::DoDataExchange(pDX);
	DDX_Check(pDX, 0x410, m_setShaderTime);
	DDX_Text(pDX, 0x4fa, m_fixedFrame);
	DDX_Text(pDX, 0x4fd, m_fixedFps);
	DDX_Text(pDX, 0x501, m_loopTimes);
	DDV_NonNegative(pDX, 0x4fd, m_fixedFps);
	DDV_NoLessThan(pDX, 0x4fa, (float)m_fixedFrame, 1.0f);
	DDV_NonNegativeInt(pDX, 0x501, m_loopTimes);
	SetStartFrameRadioGroup();
	SetPlayRateRadioGroup();
	SetLoopRadioGroup();
}

void PropPageShader::UpdateStartFrame() // original name unknown
{
	GetStartFrameModeSelection();
	SetStartFrameRadioGroup();
}

void PropPageShader::UpdatePlayRate() // original name unknown
{
	GetPlayRateModeSelection();
	SetPlayRateRadioGroup();
}

void PropPageShader::UpdateLoop() // original name unknown
{
	GetLoopModeSelection();
	SetLoopRadioGroup();
}

void PropPageShader::OnStartFrameFixed() // original name unknown
{
	GetStartFrameModeSelection();
	SetStartFrameRadioGroup();
	OnControlChanged();
}

void PropPageShader::OnStartFrameRandom() // original name unknown
{
	GetStartFrameModeSelection();
	SetStartFrameRadioGroup();
	OnControlChanged();
}

void PropPageShader::OnStartFrameIndexed() // original name unknown
{
	GetStartFrameModeSelection();
	SetStartFrameRadioGroup();
	OnControlChanged();
}

void PropPageShader::OnPlayRateFixed() // original name unknown
{
	GetPlayRateModeSelection();
	SetPlayRateRadioGroup();
	OnControlChanged();
}

void PropPageShader::OnPlayRateSyncToLifetime() // original name unknown
{
	GetPlayRateModeSelection();
	SetPlayRateRadioGroup();
	OnControlChanged();
}

void PropPageShader::OnLoopForever() // original name unknown
{
	GetLoopModeSelection();
	SetLoopRadioGroup();
	OnControlChanged();
}

void PropPageShader::OnLoopTimes() // original name unknown
{
	GetLoopModeSelection();
	SetLoopRadioGroup();
	OnControlChanged();
}

BOOL PropPageShader::OnInitDialog()
{
	SegmentPropertyPage::OnInitDialog();
	m_hasShaders = m_prim->mType != PT_LIGHT;
	int type = m_prim->mType;
	if (type == PT_PARTICLE || type == PT_TAIL || type == PT_ORIENTEDPARTICLE)
		m_hasSequence = true;
	else
		m_hasSequence = false;
	EnableMediaList(m_hasShaders);
	GetDlgItem(0x480)->EnableWindow(m_hasShaders);
	GetDlgItem(0x410)->EnableWindow(m_hasShaders);
	EnableSequenceControls(m_hasSequence);
	if (m_hasSequence)
	{
		GetStartFrameModeSelection();
		SetStartFrameRadioGroup();
		GetPlayRateModeSelection();
		SetPlayRateRadioGroup();
		GetLoopModeSelection();
		SetLoopRadioGroup();
	}
	return TRUE;
}
