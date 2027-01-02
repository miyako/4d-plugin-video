extern Txt KPASS;
extern Txt KPlugins;
extern Txt K_20;
extern Txt K_20_40;
extern Txt K_3A;
extern Txt KclassName;
extern Txt Kcode;
extern Txt Kcompile_20;
extern Txt Kerrors;
extern Txt Kfile;
extern Txt Kfolder;
extern Txt KisError;
extern Txt Kline;
extern Txt Kmessage;
extern Txt KmethodName;
extern Txt Kparent;
extern Txt KplatformPath;
extern Txt Kplugins;
extern Txt Ksuccess;
extern Txt Ksuccess_3D;
extern Txt kxaSXJFnjQng;
Asm4d_Proc proc_OUT;
extern unsigned char D_proc_COMPILE__ALL[];
void proc_COMPILE__ALL( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_proc_COMPILE__ALL);
	if (!ctx->doingAbort && c.f.fLine==0) {
		Obj l__4D__auto__iter__0;
		Obj l__4D__auto__iter__1;
		Obj lroot;
		Bool lok;
		Obj le;
		Obj lr;
		{
			Obj t0;
			c.f.fLine=5;
			if (g->Call(ctx,(PCV[]){t0.cv(),Long(4).cv()},1,1567)) goto _0;
			g->Check(ctx);
			Variant t1;
			if (g->Call(ctx,(PCV[]){t1.cv(),t0.cv(),KplatformPath.cv(),Long(11).cv()},3,1496)) goto _0;
			Obj t2;
			if (g->Call(ctx,(PCV[]){t2.cv(),t1.cv(),Long(1).cv()},2,1567)) goto _0;
			lroot=t2.get();
		}
		lok=Bool(1).get();
		{
			Variant t3;
			c.f.fLine=7;
			if (g->Call(ctx,(PCV[]){t3.cv(),lroot.cv(),Kparent.cv(),Long(56).cv()},3,1496)) goto _0;
			g->Check(ctx);
			Variant t4;
			if (g->Call(ctx,(PCV[]){t4.cv(),t3.cv(),Kparent.cv(),Long(56).cv()},3,1496)) goto _0;
			Variant t5;
			if (g->Call(ctx,(PCV[]){t5.cv(),t4.cv(),Kfile.cv(),kxaSXJFnjQng.cv()},3,1498)) goto _0;
			Variant t6;
			if (g->Call(ctx,(PCV[]){t6.cv(),lroot.cv(),Kfolder.cv(),KPlugins.cv()},3,1498)) goto _0;
			Obj t7;
			if (g->Call(ctx,(PCV[]){t7.cv(),Kplugins.cv(),t6.cv()},2,1471)) goto _0;
			Obj t8;
			if (!g->GetValue(ctx,(PCV[]){t8.cv(),t5.cv(),nullptr})) goto _0;
			Obj t9;
			if (g->Call(ctx,(PCV[]){t9.cv(),t8.cv(),t7.cv()},2,1760)) goto _0;
			Obj t10;
			if (g->Call(ctx,(PCV[]){t10.cv()},0,1760)) goto _0;
			Col t11;
			if (g->Call(ctx,(PCV[]){t11.cv(),t9.cv(),t10.cv()},2,1472)) goto _0;
			Ref t12;
			t12.setLocalRef(ctx,lr.cv());
			Obj t13;
			if (g->Call(ctx,(PCV[]){t13.cv(),t12.cv(),t11.cv()},2,1795)) goto _0;
			l__4D__auto__iter__1=t13.get();
		}
_2:
		{
			Bool t14;
			if (g->Call(ctx,(PCV[]){t14.cv(),l__4D__auto__iter__1.cv()},1,1796)) goto _0;
			if (!(t14.get())) goto _3;
		}
		{
			Variant t15;
			c.f.fLine=8;
			if (g->GetMember(ctx,lr.cv(),Kerrors.cv(),t15.cv())) goto _0;
			Ref t16;
			t16.setLocalRef(ctx,le.cv());
			Obj t17;
			if (g->Call(ctx,(PCV[]){t17.cv(),t16.cv(),t15.cv()},2,1795)) goto _0;
			l__4D__auto__iter__0=t17.get();
		}
_4:
		{
			Bool t18;
			if (g->Call(ctx,(PCV[]){t18.cv(),l__4D__auto__iter__0.cv()},1,1796)) goto _0;
			g->Check(ctx);
			if (!(t18.get())) goto _5;
		}
		{
			Variant t19;
			c.f.fLine=9;
			if (g->GetMember(ctx,le.cv(),KisError.cv(),t19.cv())) goto _0;
			Txt t20;
			if (g->Call(ctx,(PCV[]){t20.cv(),t19.cv()},1,10)) goto _0;
			Txt t21;
			g->AddString(Kcompile_20.get(),t20.get(),t21.get());
			Txt t22;
			g->AddString(t21.get(),K_20.get(),t22.get());
			Variant t23;
			if (g->GetMember(ctx,le.cv(),Kmessage.cv(),t23.cv())) goto _0;
			Txt t24;
			if (g->Call(ctx,(PCV[]){t24.cv(),t23.cv()},1,10)) goto _0;
			Txt t25;
			g->AddString(t22.get(),t24.get(),t25.get());
			Txt t26;
			g->AddString(t25.get(),K_20_40.get(),t26.get());
			Variant t27;
			if (g->GetMember(ctx,le.cv(),Kcode.cv(),t27.cv())) goto _0;
			Variant t28;
			if (g->GetMember(ctx,t27.cv(),KmethodName.cv(),t28.cv())) goto _0;
			Txt t29;
			if (g->Call(ctx,(PCV[]){t29.cv(),t28.cv()},1,10)) goto _0;
			Txt t30;
			g->AddString(t26.get(),t29.get(),t30.get());
			Variant t31;
			if (g->GetMember(ctx,le.cv(),Kcode.cv(),t31.cv())) goto _0;
			Variant t32;
			if (g->GetMember(ctx,t31.cv(),KclassName.cv(),t32.cv())) goto _0;
			Txt t33;
			if (g->Call(ctx,(PCV[]){t33.cv(),t32.cv()},1,10)) goto _0;
			Txt t34;
			g->AddString(t30.get(),t33.get(),t34.get());
			Txt t35;
			g->AddString(t34.get(),K_3A.get(),t35.get());
			Variant t36;
			if (g->GetMember(ctx,le.cv(),Kline.cv(),t36.cv())) goto _0;
			Txt t37;
			if (g->Call(ctx,(PCV[]){t37.cv(),t36.cv()},1,10)) goto _0;
			Txt t38;
			g->AddString(t35.get(),t37.get(),t38.get());
			proc_OUT(glob,ctx,1,1,(PCV[]){t38.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		asm volatile("");
		goto _4;
_5:
		{
			Obj t39;
			l__4D__auto__iter__0=t39.get();
		}
		{
			Variant t40;
			c.f.fLine=11;
			if (g->GetMember(ctx,lr.cv(),Ksuccess.cv(),t40.cv())) goto _0;
			Txt t41;
			if (g->Call(ctx,(PCV[]){t41.cv(),t40.cv()},1,10)) goto _0;
			Txt t42;
			g->AddString(Ksuccess_3D.get(),t41.get(),t42.get());
			proc_OUT(glob,ctx,1,1,(PCV[]){t42.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t43;
			c.f.fLine=12;
			if (g->GetMember(ctx,lr.cv(),Ksuccess.cv(),t43.cv())) goto _0;
			Variant t44;
			if (g->OperationOnAny(ctx,8,lok.cv(),t43.cv(),t44.cv())) goto _0;
			Bool t45;
			if (!g->GetValue(ctx,(PCV[]){t45.cv(),t44.cv(),nullptr})) goto _0;
			lok=t45.get();
		}
		asm volatile("");
		goto _2;
_3:
		{
			Obj t46;
			l__4D__auto__iter__1=t46.get();
		}
		if (!(lok.get())) goto _6;
		{
			Txt t47;
			t47=KPASS.get();
			c.f.fLine=15;
			proc_OUT(glob,ctx,1,1,(PCV[]){t47.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
_6:
		c.f.fLine=17;
		if (g->Call(ctx,(PCV[]){nullptr},0,291)) goto _0;
		g->Check(ctx);
_0:
_1:
;
	}

}
