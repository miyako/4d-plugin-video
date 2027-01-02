extern Txt K00_2Ddesign_2Epng;
extern Txt KPASS;
extern Txt KPlayer;
extern Txt Kcount;
extern Txt Kfailed;
extern Txt Kfolder;
extern Txt Kparent;
extern Txt Kpath;
extern Txt KplatformPath;
extern Txt Ktest;
extern Txt kt5FqCPiIpSg;
Asm4d_Proc proc_OUT;
extern unsigned char D_proc_GUI__DESIGN[];
void proc_GUI__DESIGN( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_proc_GUI__DESIGN);
	if (!ctx->doingAbort && c.f.fLine==0) {
		Obj l__4D__auto__mutex__0;
		{
			Obj t0;
			c.f.fLine=1;
			if (g->Call(ctx,(PCV[]){t0.cv()},0,1525)) goto _0;
			g->Check(ctx);
			Obj t1;
			if (g->Call(ctx,(PCV[]){t1.cv(),t0.cv()},1,1529)) goto _0;
			l__4D__auto__mutex__0=t1.get();
		}
		{
			Obj t2;
			c.f.fLine=2;
			if (g->Call(ctx,(PCV[]){t2.cv()},0,1525)) goto _0;
			g->Check(ctx);
			Obj t3;
			if (g->Call(ctx,(PCV[]){t3.cv(),Kcount.cv(),Long(0).cv(),Kfailed.cv(),Long(0).cv()},4,1526)) goto _0;
			if (g->SetMember(ctx,t2.cv(),Ktest.cv(),t3.cv())) goto _0;
		}
		{
			Obj t4;
			l__4D__auto__mutex__0=t4.get();
		}
		c.f.fLine=4;
		if (g->Call(ctx,(PCV[]){nullptr,KPlayer.cv()},1,1749)) goto _0;
		g->Check(ctx);
		{
			Long t5;
			c.f.fLine=5;
			if (g->Call(ctx,(PCV[]){t5.cv()},0,322)) goto _0;
			g->Check(ctx);
			if (g->Call(ctx,(PCV[]){nullptr,t5.cv(),Num(150).cv()},2,323)) goto _0;
		}
		{
			Obj t6;
			c.f.fLine=6;
			if (g->Call(ctx,(PCV[]){t6.cv(),Long(4).cv()},1,1567)) goto _0;
			g->Check(ctx);
			Variant t7;
			if (g->GetMember(ctx,t6.cv(),KplatformPath.cv(),t7.cv())) goto _0;
			Obj t8;
			if (g->Call(ctx,(PCV[]){t8.cv(),t7.cv(),Long(1).cv()},2,1567)) goto _0;
			Variant t9;
			if (g->GetMember(ctx,t8.cv(),Kparent.cv(),t9.cv())) goto _0;
			Variant t10;
			if (g->GetMember(ctx,t9.cv(),Kparent.cv(),t10.cv())) goto _0;
			Variant t11;
			if (g->Call(ctx,(PCV[]){t11.cv(),t10.cv(),Kfolder.cv(),kt5FqCPiIpSg.cv()},3,1498)) goto _0;
			Variant t12;
			if (g->GetMember(ctx,t11.cv(),Kpath.cv(),t12.cv())) goto _0;
			Variant t13;
			if (g->OperationOnAny(ctx,0,t12.cv(),K00_2Ddesign_2Epng.cv(),t13.cv())) goto _0;
			Txt t14;
			if (!g->GetValue(ctx,(PCV[]){t14.cv(),t13.cv(),nullptr})) goto _0;
			Long t15;
			t15=0;
			Txt t16;
			if (g->CallPlugin(ctx,(PCV[]){Ref(2,24).cv(),t16.cv(),t15.cv(),nullptr,(CV*)9,t14.cv(),nullptr,(CV*)33},2)) goto _0;
			proc_OUT(glob,ctx,1,1,(PCV[]){t16.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Txt t17;
			t17=KPASS.get();
			c.f.fLine=7;
			proc_OUT(glob,ctx,1,1,(PCV[]){t17.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=8;
		if (g->Call(ctx,(PCV[]){nullptr},0,291)) goto _0;
		g->Check(ctx);
_0:
_1:
;
	}

}
