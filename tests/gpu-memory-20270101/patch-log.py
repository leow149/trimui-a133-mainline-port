# adds allocation counters (PVR_MEM_LOG=1) to the driver test tree given as argument
import sys
D=sys.argv[1]+'/src/imagination/vulkan/'
def ed(f,rs):
    s=open(D+f).read()
    for a,b in rs:
        assert s.count(a)==1,(f,a,s.count(a)); s=s.replace(a,b)
    open(D+f,'w').write(s)
cnt='''int64_t pvr_memlog[2];
void pvr_memlog_add(int kind, int64_t size);
void pvr_memlog_add(int kind, int64_t size)
{
   static int on = -1;
   static int64_t last;
   if (on < 0)
      on = getenv("PVR_MEM_LOG") != NULL;
   if (!on)
      return;
   p_atomic_add(&pvr_memlog[kind], size);
   const int64_t sum = pvr_memlog[0] + pvr_memlog[1];
   if (llabs(sum - last) > (8 << 20)) {
      last = sum;
      fprintf(stderr, "MEM app %d driver %d MB\\n", (int)(pvr_memlog[0] >> 20), (int)(pvr_memlog[1] >> 20));
   }
}

'''
decl='void pvr_memlog_add(int kind, int64_t size);\n'
ed('pvr_device.c',[('VkResult pvr_AllocateMemory(',cnt+'VkResult pvr_AllocateMemory('),
 ('''                                              &mem->bo);
      if (result != VK_SUCCESS)
         goto err_vk_device_memory_destroy;
   }

   *pMem''','''                                              &mem->bo);
      if (result != VK_SUCCESS)
         goto err_vk_device_memory_destroy;
      if (getenv("PVR_MEM_LOG"))
         fprintf(stderr, "ALLOC %llu type %u\\n", (unsigned long long)mem->bo->size, pAllocateInfo->memoryTypeIndex);
   }
   pvr_memlog_add(0, mem->bo->size);

   *pMem'''),
 ('   if (mem->bo->map)\n      device->ws->ops->buffer_unmap(mem->bo, false);\n\n   device->ws','   if (mem->bo->map)\n      device->ws->ops->buffer_unmap(mem->bo, false);\n\n   pvr_memlog_add(0, -(int64_t)mem->bo->size);\n   device->ws')])
ed('pvr_bo.c',[('''                                           &pvr_bo->bo);
   if (result != VK_SUCCESS)
      goto err_free_bo;
''','''                                           &pvr_bo->bo);
   if (result != VK_SUCCESS)
      goto err_free_bo;
   pvr_memlog_add(1, pvr_bo->bo->size);
'''),('''      device->ws->ops->buffer_unmap(pvr_bo->bo, false);

   device->ws->ops->buffer_destroy(pvr_bo->bo);

   pvr_bo_free_bo''','''      device->ws->ops->buffer_unmap(pvr_bo->bo, false);

   pvr_memlog_add(1, -(int64_t)pvr_bo->bo->size);
   device->ws->ops->buffer_destroy(pvr_bo->bo);

   pvr_bo_free_bo'''),('#include "pvr_bo.h"\n','#include "pvr_bo.h"\n'+decl)])
