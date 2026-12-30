#include "stdafx.h"
#include "PropPageGeneration.h"

IMPLEMENT_DYNCREATE(PropPageGeneration, SegmentPropertyPage)

PropPageGeneration::PropPageGeneration()
	: SegmentPropertyPage(0x98)
{
	m_countMax = 0;
	m_countMin = 0;
	m_delayMax = 0;
	m_delayMin = 0;
	m_lifeMax = 0;
	m_lifeMin = 0;
	m_rangeMax = 0;
	m_rangeMin = 0;
	m_deathEffects = 0;
	m_evenDistribution = 0;
	m_stayAttached = 0;
	m_depthHack = 0;
	m_blocksSight = 0;
	m_originForwardMin = 0;
	m_originForwardMax = 0;
	m_originRightMin = 0;
	m_originRightMax = 0;
	m_originUpMin = 0;
	m_originUpMax = 0;
	m_relativeToAxis = 0;
	m_specialOffset = 0;
	m_spherical = 1;
	m_radiusMin = 0;
	m_radiusMax = 0;
	m_heightMin = 0;
	m_heightMax = 0;
	m_axisFromOffset = 0;
	m_frustumCulling = 0;
	m_cullRadius = 0;
	AddSpinEdit(0x419, 2, 10.0f, 0, 0x7fffffff, 0, 0);
	AddSpinEdit(0x41a, 2, 10.0f, 0, 0x7fffffff, 0, 0);
	AddSpinEdit(0x41b, 2, 1.0f, 0, 1000, 0, 0);
	AddSpinEdit(0x41c, 2, 1.0f, 0, 1000, 0, 0);
	AddSpinEdit(0x41d, 2, 100.0f, 0, 0x7fffffff, 0, 0);
	AddSpinEdit(0x41e, 2, 100.0f, 0, 0x7fffffff, 0, 0);
	AddSpinEdit(0x41f, 2, 100.0f, 0, 0x7fffffff, 0, 0);
	AddSpinEdit(0x421, 2, 100.0f, 0, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3f7, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3f8, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3fd, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3ff, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x402, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x404, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3ee, 2, 1.0f, 0, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3f0, 2, 1.0f, 0, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3ef, 2, 1.0f, 0, 0x7fffffff, 0, 0);
	AddSpinEdit(0x50c, 2, 1.0f, 0, 0x7fffffff, 0, 0);
	AddSpinEdit(0x420, 2, 1.0f, 0, 0x7fffffff, 0, 0);
	SetMediaType(2);
}

PropPageGeneration::~PropPageGeneration()
{
}

void PropPageGeneration::DoDataExchange(CDataExchange *pDX)
{
	SegmentPropertyPage::DoDataExchange(pDX);
	DDX_Text(pDX, 0x41c, m_countMax);
	DDX_Text(pDX, 0x41b, m_countMin);
	DDX_Text(pDX, 0x41a, m_delayMax);
	DDX_Text(pDX, 0x419, m_delayMin);
	DDX_Text(pDX, 0x41e, m_lifeMax);
	DDX_Text(pDX, 0x41d, m_lifeMin);
	DDX_Text(pDX, 0x421, m_rangeMax);
	DDX_Text(pDX, 0x41f, m_rangeMin);
	DDX_Text(pDX, 0x3f7, m_originForwardMin);
	DDX_Text(pDX, 0x3f8, m_originForwardMax);
	DDX_Text(pDX, 0x3fd, m_originRightMin);
	DDX_Text(pDX, 0x3ff, m_originRightMax);
	DDX_Text(pDX, 0x402, m_originUpMin);
	DDX_Text(pDX, 0x404, m_originUpMax);
	DDX_Text(pDX, 0x3ee, m_radiusMin);
	DDX_Text(pDX, 0x3f0, m_radiusMax);
	DDX_Text(pDX, 0x3ef, m_heightMin);
	DDX_Text(pDX, 0x50c, m_heightMax);
	DDX_Check(pDX, 0x437, m_deathEffects);
	DDX_Check(pDX, 0x401, m_evenDistribution);
	DDX_Check(pDX, 0x4d0, m_stayAttached);
	DDX_Check(pDX, 0x4d1, m_depthHack);
	DDX_Check(pDX, 0x4d7, m_blocksSight);
	DDX_Check(pDX, 0x50a, m_disableFarPlaneCulling);
	DDX_Check(pDX, 0x509, m_relativeToAxis);
	DDX_Check(pDX, 0x40e, m_specialOffset);
	DDX_Check(pDX, 0x40f, m_axisFromOffset);
	DDX_Check(pDX, 0x50b, m_frustumCulling);
	DDX_Text(pDX, 0x420, m_cullRadius);
	DDV_NonNegative(pDX, 0x41b, m_countMin);
	DDV_NonNegative(pDX, 0x41c, m_countMax);
	DDV_NonNegative(pDX, 0x419, m_delayMin);
	DDV_NonNegative(pDX, 0x41a, m_delayMax);
	DDV_NonNegative(pDX, 0x41d, m_lifeMin);
	DDV_NonNegative(pDX, 0x41e, m_lifeMax);
	DDV_NonNegative(pDX, 0x41f, m_rangeMin);
	DDV_NonNegative(pDX, 0x421, m_rangeMax);
	DDV_NonNegative(pDX, 0x3ee, m_radiusMin);
	DDV_NonNegative(pDX, 0x3f0, m_radiusMax);
	DDV_NonNegative(pDX, 0x3ef, m_heightMin);
	DDV_NonNegative(pDX, 0x50c, m_heightMax);
	DDV_NonNegative(pDX, 0x420, m_cullRadius);
	if (m_rangeMin > 0.0f && m_rangeMax > 0.0f)
		DDV_MinMax(pDX, 0x421, m_rangeMin, m_rangeMax, "Spawn Range Min", "Spawn Range Max");
	if (!pDX->m_bSaveAndValidate)
		UpdateControls();
}

void PropPageGeneration::ExchangePrimitive(bool save) // original name unknown
{
	PrimitiveTemplate *prim = m_prim;
	unsigned attributeFlags = prim->mAttributeFlags;
	unsigned spawnFlags = prim->mSpawnFlags;

	if (save)
	{
		prim->mSpawnCount.mMax = m_countMax;
		m_prim->mSpawnCount.mMin = m_countMin;
		m_prim->mSpawnDelay.mMax = m_delayMax;
		m_prim->mSpawnDelay.mMin = m_delayMin;
		m_prim->mLife.mMax = m_lifeMax;
		m_prim->mLife.mMin = m_lifeMin;
		m_prim->mSpawnRange.mMax = m_rangeMax;
		m_prim->mSpawnRange.mMin = m_rangeMin;
		m_prim->mOrigin1X.mMin = m_originForwardMin;
		m_prim->mOrigin1X.mMax = m_originForwardMax;
		m_prim->mOrigin1Y.mMin = m_originRightMin;
		m_prim->mOrigin1Y.mMax = m_originRightMax;
		m_prim->mOrigin1Z.mMin = m_originUpMin;
		m_prim->mOrigin1Z.mMax = m_originUpMax;
		m_prim->mRadius.mMin = m_radiusMin;
		m_prim->mRadius.mMax = m_radiusMax;
		m_prim->mHeight.mMin = m_heightMin;
		m_prim->mHeight.mMax = m_heightMax;
		m_prim->spawnFrustumCullRadius = m_cullRadius;
		attributeFlags = (m_blocksSight ? FX_BLOCKS_SIGHT : 0) | (m_disableFarPlaneCulling ? FX_DISABLE_FAR_PLANE_CULLING : 0) | (m_deathEffects ? FX_DEATH_FX : 0) | (m_depthHack ? FX_DEPTH_HACK : 0) | (m_stayAttached ? FX_RELATIVE : 0) | (attributeFlags & ~(FX_DEPTH_HACK | FX_RELATIVE | FX_DEATH_FX | FX_BLOCKS_SIGHT | FX_DISABLE_FAR_PLANE_CULLING));
		spawnFlags = (m_evenDistribution ? FX_EVEN_DISTRIBUTION : 0) | (m_relativeToAxis ? 0 : FX_CHEAP_ORG_CALC) | (spawnFlags & ~(FX_ORG_ON_SPHERE | FX_AXIS_FROM_SPHERE | FX_ORG_ON_CYLINDER | FX_CHEAP_ORG_CALC | FX_EVEN_DISTRIBUTION | FX_FRUSTUM_CULL));
		spawnFlags |= m_specialOffset && m_spherical ? FX_ORG_ON_SPHERE : 0;
		spawnFlags |= (m_frustumCulling ? FX_FRUSTUM_CULL : 0) | (m_axisFromOffset ? FX_AXIS_FROM_SPHERE : 0) | (m_specialOffset && !m_spherical ? FX_ORG_ON_CYLINDER : 0);
		m_prim->mAttributeFlags = attributeFlags;
		m_prim->mSpawnFlags = spawnFlags;
		SaveMediaHandles(&m_prim->mDeathFxHandles);
	}
	else
	{
		m_countMax = prim->mSpawnCount.mMax;
		m_countMin = prim->mSpawnCount.mMin;
		m_delayMax = prim->mSpawnDelay.mMax;
		m_delayMin = prim->mSpawnDelay.mMin;
		m_lifeMax = prim->mLife.mMax;
		m_lifeMin = prim->mLife.mMin;
		m_rangeMax = prim->mSpawnRange.mMax;
		m_rangeMin = prim->mSpawnRange.mMin;
		m_originForwardMin = prim->mOrigin1X.mMin;
		m_originForwardMax = prim->mOrigin1X.mMax;
		m_originRightMin = prim->mOrigin1Y.mMin;
		m_originRightMax = prim->mOrigin1Y.mMax;
		m_originUpMin = prim->mOrigin1Z.mMin;
		m_originUpMax = prim->mOrigin1Z.mMax;
		m_radiusMin = prim->mRadius.mMin;
		m_radiusMax = prim->mRadius.mMax;
		m_heightMin = prim->mHeight.mMin;
		m_heightMax = prim->mHeight.mMax;
		m_cullRadius = prim->spawnFrustumCullRadius;
		m_deathEffects = (attributeFlags & FX_DEATH_FX) != 0;
		m_stayAttached = (attributeFlags & FX_RELATIVE) != 0;
		m_depthHack = attributeFlags & FX_DEPTH_HACK;
		m_blocksSight = (attributeFlags & FX_BLOCKS_SIGHT) != 0;
		m_disableFarPlaneCulling = (attributeFlags & FX_DISABLE_FAR_PLANE_CULLING) != 0;
		m_relativeToAxis = (spawnFlags & FX_CHEAP_ORG_CALC) == 0;
		m_specialOffset = (spawnFlags & (FX_ORG_ON_SPHERE | FX_ORG_ON_CYLINDER)) != 0;
		m_spherical = spawnFlags & FX_ORG_ON_SPHERE;
		m_axisFromOffset = (spawnFlags & FX_AXIS_FROM_SPHERE) != 0;
		m_evenDistribution = (spawnFlags & FX_EVEN_DISTRIBUTION) != 0;
		m_frustumCulling = (spawnFlags & FX_FRUSTUM_CULL) != 0;
		LoadMediaHandles(&prim->mDeathFxHandles);
	}
	SegmentPropertyPage::ExchangePrimitive(save);
}

BEGIN_MESSAGE_MAP(PropPageGeneration, SegmentPropertyPage)
	ON_BN_CLICKED(1079, OnDeathEffects)
	ON_BN_CLICKED(1025, OnControlChanged)
	ON_BN_CLICKED(1232, OnControlChanged)
	ON_BN_CLICKED(1233, OnControlChanged)
	ON_BN_CLICKED(1239, OnControlChanged)
	ON_BN_CLICKED(1290, OnControlChanged)
	ON_BN_CLICKED(1038, OnSpecialOffset)
	ON_BN_CLICKED(1209, OnSpherical)
	ON_BN_CLICKED(1107, OnCylindrical)
	ON_BN_CLICKED(1039, OnControlChanged)
	ON_BN_CLICKED(1289, OnRelativeToAxis)
	ON_BN_CLICKED(1291, OnFrustumCulling)
	ON_EN_CHANGE(1052, OnControlChanged)
	ON_EN_CHANGE(1051, OnControlChanged)
	ON_EN_CHANGE(1050, OnControlChanged)
	ON_EN_CHANGE(1049, OnControlChanged)
	ON_EN_CHANGE(1054, OnControlChanged)
	ON_EN_CHANGE(1053, OnControlChanged)
	ON_EN_CHANGE(1057, OnControlChanged)
	ON_EN_CHANGE(1055, OnControlChanged)
	ON_EN_CHANGE(1015, OnControlChanged)
	ON_EN_CHANGE(1016, OnControlChanged)
	ON_EN_CHANGE(1021, OnControlChanged)
	ON_EN_CHANGE(1023, OnControlChanged)
	ON_EN_CHANGE(1026, OnControlChanged)
	ON_EN_CHANGE(1028, OnControlChanged)
	ON_EN_CHANGE(1006, OnControlChanged)
	ON_EN_CHANGE(1008, OnControlChanged)
	ON_EN_CHANGE(1007, OnControlChanged)
	ON_EN_CHANGE(1292, OnControlChanged)
	ON_EN_CHANGE(1056, OnControlChanged)
END_MESSAGE_MAP()

void PropPageGeneration::EnableOffsetControls(bool enable)
{
	GetDlgItem(0x40e)->EnableWindow(enable);
	if (enable)
		enable = ((CButton *)GetDlgItem(0x40e))->GetCheck() == 1;
	GetDlgItem(0x4b9)->EnableWindow(enable);
	GetDlgItem(0x453)->EnableWindow(enable);
	GetDlgItem(0x3ee)->EnableWindow(enable);
	GetDlgItem(0x3f0)->EnableWindow(enable);
	GetDlgItem(0x3ef)->EnableWindow(enable);
	GetDlgItem(0x50c)->EnableWindow(enable);
	GetDlgItem(0x46f)->EnableWindow(enable);
	GetDlgItem(0x475)->EnableWindow(enable);
	GetDlgItem(0x40f)->EnableWindow(enable);
	((CButton *)GetDlgItem(0x4b9))->SetCheck(m_spherical != 0);
	((CButton *)GetDlgItem(0x453))->SetCheck(m_spherical == 0);
}

void PropPageGeneration::EnableCountControls(bool enable) // original name unknown
{
	GetDlgItem(0x41c)->EnableWindow(enable);
	GetDlgItem(0x41b)->EnableWindow(enable);
	GetDlgItem(0x461)->EnableWindow(enable);
	GetDlgItem(0x401)->EnableWindow(enable);
}

void PropPageGeneration::EnableLifeControls(bool enable) // original name unknown
{
	GetDlgItem(0x41e)->EnableWindow(enable);
	GetDlgItem(0x41d)->EnableWindow(enable);
	GetDlgItem(0x462)->EnableWindow(enable);
}

void PropPageGeneration::EnableDeathEffects(bool enable) // original name unknown
{
	GetDlgItem(0x437)->EnableWindow(enable);
	GetDlgItem(0x481)->EnableWindow(enable);
	if (enable)
		enable = ((CButton *)GetDlgItem(0x437))->GetCheck() == 1;
	EnableMediaList(enable);
}

void PropPageGeneration::UpdateAxisNames() // original name unknown
{
	bool axis = ((CButton *)GetDlgItem(0x509))->GetCheck() == 1;
	SetAxisLabels(axis, 0x47d, 0x47e, 0x47f);
}

void PropPageGeneration::UpdateFrustumCulling() // original name unknown
{
	bool on = ((CButton *)GetDlgItem(0x50b))->GetCheck() == 1;
	GetDlgItem(0x464)->EnableWindow(on);
	GetDlgItem(0x420)->EnableWindow(on);
}

void PropPageGeneration::UpdateControls() // original name unknown
{
	bool countEnable;
	bool rateEnable;
	bool checkEnable;
	bool spawnEnable;
	bool originEnable;

	switch (m_prim->mType)
	{
	case PT_DECAL:
		rateEnable = false;
		originEnable = true;
		spawnEnable = false;
		countEnable = true;
		checkEnable = false;
		break;
	case PT_FXRUNNER:
		rateEnable = false;
		originEnable = true;
		spawnEnable = false;
		countEnable = true;
		checkEnable = false;
		break;
	case PT_SCREENFLASH:
		rateEnable = true;
		spawnEnable = false;
		originEnable = false;
		countEnable = true;
		checkEnable = false;
		break;
	case PT_LIGHT:
		rateEnable = true;
		countEnable = false;
		spawnEnable = false;
		originEnable = true;
		checkEnable = false;
		break;
	case PT_CAMERASHAKE:
		rateEnable = true;
		countEnable = false;
		spawnEnable = false;
		originEnable = true;
		checkEnable = false;
		break;
	case PT_PARTICLE:
		rateEnable = true;
		countEnable = true;
		checkEnable = true;
		spawnEnable = true;
		originEnable = true;
		break;
	default:
		rateEnable = true;
		spawnEnable = true;
		originEnable = true;
		countEnable = true;
		checkEnable = false;
		break;
	}
	EnableCountControls(countEnable);
	EnableLifeControls(rateEnable);
	GetDlgItem(0x4d7)->EnableWindow(checkEnable);
	EnableDeathEffects(spawnEnable);
	EnableOffsetControls(originEnable);
	UpdateFrustumCulling();
	UpdateAxisNames();
}

BOOL PropPageGeneration::OnInitDialog()
{
	SegmentPropertyPage::OnInitDialog();
	UpdateControls();
	return TRUE;
}

void PropPageGeneration::OnDeathEffects() // original name unknown
{
	UpdateControls();
	OnControlChanged();
}

void PropPageGeneration::OnSpecialOffset() // original name unknown
{
	UpdateControls();
	OnControlChanged();
}

void PropPageGeneration::OnSpherical() // original name unknown
{
	m_spherical = 1;
	UpdateControls();
	OnControlChanged();
}

void PropPageGeneration::OnCylindrical() // original name unknown
{
	m_spherical = 0;
	UpdateControls();
	OnControlChanged();
}

void PropPageGeneration::OnRelativeToAxis() // original name unknown
{
	UpdateControls();
	OnControlChanged();
}

void PropPageGeneration::OnFrustumCulling() // original name unknown
{
	UpdateControls();
	OnControlChanged();
}
