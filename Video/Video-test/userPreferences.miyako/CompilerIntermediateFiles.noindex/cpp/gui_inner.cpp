extern Txt Kautoplay;
extern Txt Kinner;
extern Txt Kinner_20source;
extern Txt Kmovie;
extern Txt Kopen;
extern Txt Kpath;
Asm4d_Proc proc_TEST__CHECK;
extern unsigned char D_proc_GUI__INNER[];
void proc_GUI__INNER( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_proc_GUI__INNER);
	if (!ctx->doingAbort && c.f.fLine==0) {
		new ( outResult) Long();
		{
			Variant t0;
			c.f.fLine=2;
			if (g->Call(ctx,(PCV[]){t0.cv(),Kinner.cv()},1,1743)) goto _0;
			g->Check(ctx);
			Long t1;
			if (!g->GetValue(ctx,(PCV[]){t1.cv(),t0.cv(),nullptr})) goto _0;
			Res<Long>(outResult)=t1.get();
		}
		{
			Bool t2;
			c.f.fLine=3;
			t2=g->CompareString(ctx,Parm<Txt>(inParams,1).get(),Kopen.get())==0;
			if (!(t2.get())) goto _2;
		}
		{
			Obj t3;
			c.f.fLine=4;
			if (g->Call(ctx,(PCV[]){t3.cv()},0,1525)) goto _0;
			g->Check(ctx);
			Variant t4;
			if (g->GetMember(ctx,t3.cv(),Kmovie.cv(),t4.cv())) goto _0;
			Variant t5;
			if (g->GetMember(ctx,t4.cv(),Kpath.cv(),t5.cv())) goto _0;
			Bool t6;
			t6=Bool(1).get();
			Obj t7;
			if (g->Call(ctx,(PCV[]){t7.cv(),Kautoplay.cv(),t6.cv()},2,1471)) goto _0;
			Txt t8;
			if (!g->GetValue(ctx,(PCV[]){t8.cv(),t5.cv(),nullptr})) goto _0;
			Long t9;
			t9=Res<Long>(outResult).get();
			Long t10;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,4).cv(),t10.cv(),t9.cv(),Res<Long>(outResult).cv(),(CV*)9,t8.cv(),nullptr,(CV*)33,t7.cv(),nullptr,(CV*)38},3)) goto _0;
			Bool t11;
			t11=0==t10.get();
			Txt t12;
			t12=Kinner_20source.get();
			Bool t13;
			t13=t11.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t13.cv(),t12.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
_2:
_0:
_1:
;
	}

}
