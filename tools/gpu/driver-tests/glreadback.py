# glreadback.py: time to read a buffer back on the CPU after the GPU wrote it (EGL surfaceless, GLES3)
import ctypes as C,time,statistics as st
E=C.CDLL('libEGL.so.1');G=C.CDLL('libGLESv2.so.2');E.eglGetProcAddress.restype=C.c_void_p;E.eglCreateContext.restype=C.c_void_p;G.glMapBufferRange.restype=C.c_void_p
d=C.CFUNCTYPE(C.c_void_p,C.c_uint,C.c_void_p,C.c_void_p)(E.eglGetProcAddress(b'eglGetPlatformDisplay'))(0x31DD,None,None);a=C.c_int();E.eglInitialize(C.c_void_p(d),C.byref(a),C.byref(a));E.eglBindAPI(0x30A0)
c=E.eglCreateContext(C.c_void_p(d),None,None,(C.c_int*3)(0x3098,3,0x3038));E.eglMakeCurrent(C.c_void_p(d),None,None,C.c_void_p(c))
L=lambda x:C.c_ssize_t(x);RT=0x8F36;WT=0x8F37;PP=0x88EB
def bufs(size,use):
    b=(C.c_uint*2)();G.glGenBuffers(2,b);G.glBindBuffer(RT,b[0]);G.glBufferData(RT,L(size),(C.c_ubyte*size)(*([7]*size)) if size<=65536 else bytes([7])*size,0x88E4);G.glBindBuffer(WT,b[1]);G.glBufferData(WT,L(size),None,use);return b
out=(C.c_ubyte*(1<<22))()
for size in (256,4096,65536,1<<20,1<<22):
    r=[]
    for nm,use in (('STATIC_DRAW',0x88E4),('DYNAMIC_DRAW',0x88E8),('STREAM_READ',0x88E1)):
        b=bufs(size,use);t=[]
        for n in range(40):
            G.glBindBuffer(RT,b[0]);G.glBindBuffer(WT,b[1]);G.glCopyBufferSubData(RT,WT,L(0),L(0),L(size));G.glFinish();s=time.perf_counter();p=G.glMapBufferRange(WT,L(0),L(size),1);C.memmove(out,p,size);G.glUnmapBuffer(WT);t.append(1e3*(time.perf_counter()-s))
            if out[size-1]!=7:print('WRONG DATA')
        r.append('%s %.2f'%(nm,st.median(t)));G.glDeleteBuffers(2,b)
    print('buffer %7d B ms:'%size,'  '.join(r))
t=C.c_uint();fb=C.c_uint();G.glGenTextures(1,C.byref(t));G.glBindTexture(0xDE1,t);G.glTexStorage2D(0xDE1,1,0x8058,1280,720);G.glGenFramebuffers(1,C.byref(fb));G.glBindFramebuffer(0x8D40,fb);G.glFramebufferTexture2D(0x8D40,0x8CE0,0xDE1,t,0)
for nm,use in (('STATIC_DRAW',0x88E4),('STREAM_READ',0x88E1)):
    b=bufs(1280*720*4,use);G.glBindBuffer(PP,b[1]);v=[]
    for n in range(30):
        G.glClear(0x4000);G.glReadPixels(0,0,1280,720,0x1908,0x1401,None);G.glFinish();s=time.perf_counter();p=G.glMapBufferRange(PP,L(0),L(3686400),1);C.memmove(out,p,3686400);G.glUnmapBuffer(PP);v.append(1e3*(time.perf_counter()-s))
    print('720p pixel buffer %s %.2f ms'%(nm,st.median(v)))
