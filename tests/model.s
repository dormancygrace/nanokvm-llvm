th.vsetvli zero,zero,e32,m1
th.vle.v v8,(a0)
th.vle.v v9,(a1)
th.vadd.vv v10,v8,v9
th.vdivu.vv v11,v10,v9
th.vfdiv.vv v12,v10,v9
th.vse.v v10,(a2)
