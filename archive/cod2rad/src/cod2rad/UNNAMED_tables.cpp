/* unknown TU between groundlight and lightgrid: no code survives in retail, only these tables
   (factorials and odd double factorials) and the literals 2.0, 255.0f, 1/32f of its stripped code */

extern const double UNNAMED_00441280[17] =
{
	1.0, 1.0, 2.0, 6.0, 24.0, 120.0, 720.0, 5040.0, 40320.0, 362880.0, 3628800.0, 39916800.0,
	479001600.0, 6227020800.0, 87178291200.0, 130767436800.0, 2092278988800.0
};
extern const double UNNAMED_00441308[9] =
{
	1.0, 1.0, 3.0, 15.0, 105.0, 945.0, 10395.0, 135135.0, 2027025.0
};

// stand-in, text unknown: uses the three literals in retail order
float UNNAMED_TablesLiterals(float x)
{
	x *= 0.03125f;
	x -= 255.0f;
	return (float)(2.0 - x);
}
