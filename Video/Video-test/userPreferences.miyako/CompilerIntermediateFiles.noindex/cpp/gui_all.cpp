extern Txt K;
extern Txt KPASS;
extern Txt KPlayer;
extern Txt K_20checks_2C_20;
extern Txt K_20failed;
extern Txt Kafter_2020_20more_3A_20;
extern Txt Kafter_20close_3A_20;
extern Txt KcloseOnEnd;
extern Txt Kcount;
extern Txt Kdir;
extern Txt Kended;
extern Txt Kfailed;
extern Txt Kfolder;
extern Txt KindexOf;
extern Txt Klog;
extern Txt Kmovie;
extern Txt Knumbered_2Emp4;
extern Txt Kparent;
extern Txt Kpath;
extern Txt KplatformPath;
extern Txt Kquick;
extern Txt Kround;
extern Txt Ktest;
extern Txt Kvideo;
extern Txt kWtt4Ubq9AWU;
extern Txt kceuBJIIjMlo;
extern Txt kt5FqCPiIpSg;
Asm4d_Proc proc_OUT;
Asm4d_Proc proc_TEST__CHECK;
Asm4d_Proc proc_TEST__MEDIA;
extern unsigned char D_proc_GUI__ALL[];
void proc_GUI__ALL( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_proc_GUI__ALL);
	if (!ctx->doingAbort && c.f.fLine==0) {
		Obj lf;
		Long li;
		Long lw;
		Obj l__4D__auto__mutex__0;
		Long v0;
		Long v1;
		{
			Obj t0;
			c.f.fLine=3;
			if (g->Call(ctx,(PCV[]){t0.cv()},0,1525)) goto _0;
			g->Check(ctx);
			Obj t1;
			if (g->Call(ctx,(PCV[]){t1.cv(),t0.cv()},1,1529)) goto _0;
			l__4D__auto__mutex__0=t1.get();
		}
		{
			Obj t2;
			c.f.fLine=4;
			if (g->Call(ctx,(PCV[]){t2.cv()},0,1525)) goto _0;
			g->Check(ctx);
			Obj t3;
			if (g->Call(ctx,(PCV[]){t3.cv(),Kcount.cv(),Long(0).cv(),Kfailed.cv(),Long(0).cv()},4,1526)) goto _0;
			if (g->SetMember(ctx,t2.cv(),Ktest.cv(),t3.cv())) goto _0;
		}
		{
			Obj t4;
			c.f.fLine=5;
			if (g->Call(ctx,(PCV[]){t4.cv()},0,1525)) goto _0;
			g->Check(ctx);
			Txt t5;
			t5=Knumbered_2Emp4.get();
			Txt t6;
			proc_TEST__MEDIA(glob,ctx,1,1,(PCV[]){t5.cv()},t6.cv());
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
			Obj t7;
			if (g->Call(ctx,(PCV[]){t7.cv(),Kpath.cv(),t6.cv()},2,1526)) goto _0;
			if (g->SetMember(ctx,t4.cv(),Kmovie.cv(),t7.cv())) goto _0;
		}
		{
			Obj t8;
			l__4D__auto__mutex__0=t8.get();
		}
		{
			Txt t9;
			t9=Knumbered_2Emp4.get();
			Txt t10;
			c.f.fLine=7;
			proc_TEST__MEDIA(glob,ctx,1,1,(PCV[]){t9.cv()},t10.cv());
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
			Bool t11;
			t11=Bool(0).get();
			Bool t12;
			t12=Bool(0).get();
			Obj t13;
			if (g->Call(ctx,(PCV[]){t13.cv(),Kmovie.cv(),t10.cv(),Kquick.cv(),t12.cv(),KcloseOnEnd.cv(),t11.cv()},6,1471)) goto _0;
			g->Check(ctx);
			lf=t13.get();
		}
		{
			Obj t14;
			c.f.fLine=8;
			if (g->Call(ctx,(PCV[]){t14.cv(),Long(4).cv()},1,1567)) goto _0;
			g->Check(ctx);
			Variant t15;
			if (g->Call(ctx,(PCV[]){t15.cv(),t14.cv(),KplatformPath.cv(),Long(11).cv()},3,1496)) goto _0;
			Obj t16;
			if (g->Call(ctx,(PCV[]){t16.cv(),t15.cv(),Long(1).cv()},2,1567)) goto _0;
			Variant t17;
			if (g->Call(ctx,(PCV[]){t17.cv(),t16.cv(),Kparent.cv(),Long(56).cv()},3,1496)) goto _0;
			Variant t18;
			if (g->Call(ctx,(PCV[]){t18.cv(),t17.cv(),Kparent.cv(),Long(56).cv()},3,1496)) goto _0;
			Variant t19;
			if (g->Call(ctx,(PCV[]){t19.cv(),t18.cv(),Kfolder.cv(),kt5FqCPiIpSg.cv()},3,1498)) goto _0;
			Variant t20;
			if (g->Call(ctx,(PCV[]){t20.cv(),t19.cv(),Kpath.cv(),Long(11).cv()},3,1496)) goto _0;
			if (g->SetMember(ctx,lf.cv(),Kdir.cv(),t20.cv())) goto _0;
		}
		{
			Long t21;
			c.f.fLine=9;
			if (g->Call(ctx,(PCV[]){t21.cv(),KPlayer.cv(),Long(8).cv(),Long(200).cv(),Long(120).cv()},4,675)) goto _0;
			g->Check(ctx);
			lw=t21.get();
		}
		c.f.fLine=10;
		if (g->Call(ctx,(PCV[]){nullptr,KPlayer.cv(),lf.cv()},2,40)) goto _0;
		g->Check(ctx);
		c.f.fLine=11;
		if (g->Call(ctx,(PCV[]){nullptr,lw.cv()},1,154)) goto _0;
		g->Check(ctx);
		{
			Variant t22;
			c.f.fLine=12;
			if (g->GetMember(ctx,lf.cv(),Klog.cv(),t22.cv())) goto _0;
			Variant t23;
			if (g->Call(ctx,(PCV[]){t23.cv(),t22.cv(),KindexOf.cv(),Kended.cv()},3,1498)) goto _0;
			g->Check(ctx);
			Bool t24;
			if (g->OperationOnAny(ctx,12,t23.cv(),Num(0).cv(),t24.cv())) goto _0;
			Txt t25;
			t25=kWtt4Ubq9AWU.get();
			Bool t26;
			t26=t24.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t26.cv(),t25.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t27;
			c.f.fLine=13;
			if (g->GetMember(ctx,lf.cv(),Kvideo.cv(),t27.cv())) goto _0;
			Long t28;
			if (!g->GetValue(ctx,(PCV[]){t28.cv(),t27.cv(),nullptr})) goto _0;
			Long t29;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,24).cv(),t29.cv(),t28.cv(),nullptr,(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t30;
			t30=-1==t29.get();
			Txt t31;
			t31=kceuBJIIjMlo.get();
			Bool t32;
			t32=t30.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t32.cv(),t31.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t33;
			c.f.fLine=14;
			if (g->Call(ctx,(PCV[]){t33.cv()},0,322)) goto _0;
			g->Check(ctx);
			if (g->Call(ctx,(PCV[]){nullptr,t33.cv(),Num(20).cv()},2,323)) goto _0;
		}
		{
			Txt t34;
			t34=K.get();
			Long t35;
			t35=0;
			Txt t36;
			c.f.fLine=15;
			if (g->CallPlugin(ctx,(PCV[]){Ref(2,24).cv(),t36.cv(),t35.cv(),nullptr,(CV*)9,t34.cv(),nullptr,(CV*)33},2)) goto _0;
			g->Check(ctx);
			Txt t37;
			g->AddString(Kafter_20close_3A_20.get(),t36.get(),t37.get());
			proc_OUT(glob,ctx,1,1,(PCV[]){t37.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		li=1;
		v0=20;
		asm volatile("");
		goto _2;
_4:
		{
			Txt t38;
			t38=Knumbered_2Emp4.get();
			Txt t39;
			c.f.fLine=17;
			proc_TEST__MEDIA(glob,ctx,1,1,(PCV[]){t38.cv()},t39.cv());
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
			Bool t40;
			t40=Bool(1).get();
			Obj t41;
			if (g->Call(ctx,(PCV[]){t41.cv(),Kmovie.cv(),t39.cv(),Kquick.cv(),t40.cv(),Kround.cv(),li.cv()},6,1471)) goto _0;
			g->Check(ctx);
			lf=t41.get();
		}
		{
			Long t42;
			c.f.fLine=18;
			if (g->Call(ctx,(PCV[]){t42.cv(),KPlayer.cv(),Long(8).cv(),Long(200).cv(),Long(120).cv()},4,675)) goto _0;
			g->Check(ctx);
			lw=t42.get();
		}
		c.f.fLine=19;
		if (g->Call(ctx,(PCV[]){nullptr,KPlayer.cv(),lf.cv()},2,40)) goto _0;
		g->Check(ctx);
		c.f.fLine=20;
		if (g->Call(ctx,(PCV[]){nullptr,lw.cv()},1,154)) goto _0;
		g->Check(ctx);
_3:
		li=li.get()+1;
_2:
		if (li.get()<=v0.get()) goto _4;
_5:
		{
			Long t45;
			c.f.fLine=22;
			if (g->Call(ctx,(PCV[]){t45.cv()},0,322)) goto _0;
			g->Check(ctx);
			if (g->Call(ctx,(PCV[]){nullptr,t45.cv(),Num(20).cv()},2,323)) goto _0;
		}
		{
			Txt t46;
			t46=K.get();
			Long t47;
			t47=0;
			Txt t48;
			c.f.fLine=23;
			if (g->CallPlugin(ctx,(PCV[]){Ref(2,24).cv(),t48.cv(),t47.cv(),nullptr,(CV*)9,t46.cv(),nullptr,(CV*)33},2)) goto _0;
			g->Check(ctx);
			Txt t49;
			g->AddString(Kafter_2020_20more_3A_20.get(),t48.get(),t49.get());
			proc_OUT(glob,ctx,1,1,(PCV[]){t49.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t50;
			c.f.fLine=24;
			if (g->Call(ctx,(PCV[]){t50.cv()},0,1525)) goto _0;
			g->Check(ctx);
			Variant t51;
			if (g->GetMember(ctx,t50.cv(),Ktest.cv(),t51.cv())) goto _0;
			Variant t52;
			if (g->GetMember(ctx,t51.cv(),Kcount.cv(),t52.cv())) goto _0;
			Txt t53;
			if (g->Call(ctx,(PCV[]){t53.cv(),t52.cv()},1,10)) goto _0;
			Txt t54;
			g->AddString(t53.get(),K_20checks_2C_20.get(),t54.get());
			Obj t55;
			if (g->Call(ctx,(PCV[]){t55.cv()},0,1525)) goto _0;
			Variant t56;
			if (g->GetMember(ctx,t55.cv(),Ktest.cv(),t56.cv())) goto _0;
			Variant t57;
			if (g->GetMember(ctx,t56.cv(),Kfailed.cv(),t57.cv())) goto _0;
			Txt t58;
			if (g->Call(ctx,(PCV[]){t58.cv(),t57.cv()},1,10)) goto _0;
			Txt t59;
			g->AddString(t54.get(),t58.get(),t59.get());
			Txt t60;
			g->AddString(t59.get(),K_20failed.get(),t60.get());
			proc_OUT(glob,ctx,1,1,(PCV[]){t60.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t61;
			c.f.fLine=25;
			if (g->Call(ctx,(PCV[]){t61.cv()},0,1525)) goto _0;
			g->Check(ctx);
			Variant t62;
			if (g->GetMember(ctx,t61.cv(),Ktest.cv(),t62.cv())) goto _0;
			Variant t63;
			if (g->GetMember(ctx,t62.cv(),Kfailed.cv(),t63.cv())) goto _0;
			Bool t64;
			if (g->OperationOnAny(ctx,6,t63.cv(),Num(0).cv(),t64.cv())) goto _0;
			if (!(t64.get())) goto _6;
		}
		{
			Txt t65;
			t65=KPASS.get();
			c.f.fLine=26;
			proc_OUT(glob,ctx,1,1,(PCV[]){t65.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
_6:
		c.f.fLine=28;
		if (g->Call(ctx,(PCV[]){nullptr},0,291)) goto _0;
		g->Check(ctx);
_0:
_1:
;
	}

}
