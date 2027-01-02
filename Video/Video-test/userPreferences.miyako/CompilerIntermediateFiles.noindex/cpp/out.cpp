extern unsigned char D_proc_OUT[];
void proc_OUT( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_proc_OUT);
	if (!ctx->doingAbort && c.f.fLine==0) {
		{
			Txt t0;
			c.f.fLine=2;
			if (g->Call(ctx,(PCV[]){t0.cv(),Long(10).cv()},1,90)) goto _0;
			Txt t1;
			g->AddString(Parm<Txt>(inParams,1).get(),t0.get(),t1.get());
			if (g->Call(ctx,(PCV[]){nullptr,Long(6).cv(),t1.cv(),Long(0).cv()},3,667)) goto _0;
			g->Check(ctx);
		}
_0:
_1:
;
	}

}
