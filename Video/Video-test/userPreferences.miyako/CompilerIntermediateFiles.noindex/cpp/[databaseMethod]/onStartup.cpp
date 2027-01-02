extern Txt Ktest__error;
extern unsigned char D_db_1[];
void db_1( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_db_1);
	if (!ctx->doingAbort && c.f.fLine==0) {
		Txt lvalue;
		Num lignored;
		c.f.fLine=3;
		if (g->Call(ctx,(PCV[]){nullptr,Ktest__error.cv(),Long(1).cv()},2,155)) goto _0;
		g->Check(ctx);
		{
			Ref t0;
			t0.setLocalRef(ctx,lvalue.cv());
			Num t1;
			c.f.fLine=4;
			if (g->Call(ctx,(PCV[]){t1.cv(),Long(108).cv(),t0.cv()},2,643)) goto _0;
			g->Check(ctx);
			lignored=t1.get();
		}
		{
			Long t2;
			t2=lvalue.get().fLength;
			if (0>=t2.get()) goto _2;
		}
		c.f.fLine=6;
		if (g->Call(ctx,(PCV[]){nullptr,lvalue.cv()},1,1007)) goto _0;
		g->Check(ctx);
_2:
_0:
_1:
;
	}

}
