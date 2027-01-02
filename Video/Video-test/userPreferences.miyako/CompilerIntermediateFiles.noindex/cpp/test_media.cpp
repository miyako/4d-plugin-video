extern Txt Kfile;
extern Txt Kparent;
extern Txt KplatformPath;
extern Txt kDFjG6M_MV0E;
extern unsigned char D_proc_TEST__MEDIA[];
void proc_TEST__MEDIA( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_proc_TEST__MEDIA);
	if (!ctx->doingAbort && c.f.fLine==0) {
		Obj lroot;
		new ( outResult) Txt();
		{
			Obj t0;
			c.f.fLine=4;
			if (g->Call(ctx,(PCV[]){t0.cv(),Long(4).cv()},1,1567)) goto _0;
			g->Check(ctx);
			Variant t1;
			if (g->Call(ctx,(PCV[]){t1.cv(),t0.cv(),KplatformPath.cv(),Long(11).cv()},3,1496)) goto _0;
			Obj t2;
			if (g->Call(ctx,(PCV[]){t2.cv(),t1.cv(),Long(1).cv()},2,1567)) goto _0;
			Variant t3;
			if (g->Call(ctx,(PCV[]){t3.cv(),t2.cv(),Kparent.cv(),Long(56).cv()},3,1496)) goto _0;
			Variant t4;
			if (g->Call(ctx,(PCV[]){t4.cv(),t3.cv(),Kparent.cv(),Long(56).cv()},3,1496)) goto _0;
			Obj t5;
			if (!g->GetValue(ctx,(PCV[]){t5.cv(),t4.cv(),nullptr})) goto _0;
			lroot=t5.get();
		}
		{
			Txt t6;
			g->AddString(kDFjG6M_MV0E.get(),Parm<Txt>(inParams,1).get(),t6.get());
			Variant t7;
			c.f.fLine=5;
			if (g->Call(ctx,(PCV[]){t7.cv(),lroot.cv(),Kfile.cv(),t6.cv()},3,1498)) goto _0;
			g->Check(ctx);
			Variant t8;
			if (g->Call(ctx,(PCV[]){t8.cv(),t7.cv(),KplatformPath.cv(),Long(11).cv()},3,1496)) goto _0;
			Txt t9;
			if (!g->GetValue(ctx,(PCV[]){t9.cv(),t8.cv(),nullptr})) goto _0;
			Res<Txt>(outResult)=t9.get();
		}
_0:
_1:
;
	}

}
