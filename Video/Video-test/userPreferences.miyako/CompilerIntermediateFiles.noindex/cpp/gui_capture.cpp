extern Txt K_20_20capture_20;
extern Txt K_2Epng;
extern Txt K_3A_20;
extern Txt Kdir;
Asm4d_Proc proc_OUT;
extern unsigned char D_proc_GUI__CAPTURE[];
void proc_GUI__CAPTURE( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_proc_GUI__CAPTURE);
	if (!ctx->doingAbort && c.f.fLine==0) {
		{
			Txt t0;
			g->AddString(K_20_20capture_20.get(),Parm<Txt>(inParams,1).get(),t0.get());
			Txt t1;
			g->AddString(t0.get(),K_3A_20.get(),t1.get());
			Obj t2;
			c.f.fLine=2;
			if (g->Call(ctx,(PCV[]){t2.cv()},0,1466)) goto _0;
			Variant t3;
			if (g->GetMember(ctx,t2.cv(),Kdir.cv(),t3.cv())) goto _0;
			Variant t4;
			if (g->OperationOnAny(ctx,0,t3.cv(),Parm<Txt>(inParams,1).cv(),t4.cv())) goto _0;
			Variant t5;
			if (g->OperationOnAny(ctx,0,t4.cv(),K_2Epng.cv(),t5.cv())) goto _0;
			Txt t6;
			if (!g->GetValue(ctx,(PCV[]){t6.cv(),t5.cv(),nullptr})) goto _0;
			Long t7;
			t7=Parm<Long>(inParams,2).get();
			Txt t8;
			if (g->CallPlugin(ctx,(PCV[]){Ref(2,24).cv(),t8.cv(),t7.cv(),Parm<Long>(inParams,2).cv(),(CV*)9,t6.cv(),nullptr,(CV*)33},2)) goto _0;
			g->Check(ctx);
			Txt t9;
			g->AddString(t1.get(),t8.get(),t9.get());
			proc_OUT(glob,ctx,1,1,(PCV[]){t9.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
_0:
_1:
;
	}

}
