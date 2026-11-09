"""Generate named probe fields from the pinned Khronos header (not ABI casts)."""
import pathlib
import re

root = pathlib.Path(__file__).resolve().parent.parent
header = (root / 'lab/vendor/include/vulkan/vulkan_core.h').read_text(encoding='utf-8-sig')

def fields(name):
    return re.search(r'typedef struct ' + name + r' \{(.*?)\} ' + name + ';', header, re.S)[1]

out = []
for name, enum, minimum, member in [
    ('VkPhysicalDeviceFeatures', None, None, 'base'),
    ('VkPhysicalDeviceVulkan11Features', 'VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES', 'VK_API_VERSION_1_2', 'core11'),
    ('VkPhysicalDeviceVulkan12Features', 'VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES', 'VK_API_VERSION_1_2', 'core12'),
    ('VkPhysicalDeviceVulkan13Features', 'VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES', 'VK_API_VERSION_1_3', 'core13'),
    ('VkPhysicalDeviceVulkan14Features', 'VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES', 'VK_API_VERSION_1_4', 'core14'),
]:
    out.append(('if(p.apiVersion>=' + minimum + ') ' if minimum else '') + '{')
    out.append(name + ' f{}; Json j;')
    if enum:
        out.append('f.sType=' + enum + '; VkPhysicalDeviceFeatures2 q{}; q.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2; q.pNext=&f; vkGetPhysicalDeviceFeatures2(pd,&q);')
    else:
        out.append('vkGetPhysicalDeviceFeatures(pd,&f);')
    for field in re.findall(r'VkBool32\s+(\w+);', fields(name)):
        out.append('j.flag("' + field + '",f.' + field + ');')
    out.append('features.raw("' + member + '",j.done()); }')
(root / 'lab/native/features.inc').write_text('\n'.join(out) + '\n')
out = []
for typ, field, count in re.findall(r'(uint32_t|int32_t|VkDeviceSize|VkSampleCountFlags|float|size_t|VkBool32)\s+(\w+)(?:\[(\d+)\])?;', fields('VkPhysicalDeviceLimits')):
    if count:
        for i in range(int(count)):
            out.append(f'limits.num("{field}_{i}",p.limits.{field}[{i}]);')
    else:
        out.append(f'limits.num("{field}",p.limits.{field});')
(root / 'lab/native/limits.inc').write_text('\n'.join(out) + '\n')
body = re.search(r'typedef enum VkFormat \{(.*?)\} VkFormat;', header, re.S)[1]
formats = re.findall(r'(VK_FORMAT_\w+)\s*=\s*(\d+)', body)
(root / 'lab/native/formats.inc').write_text(''.join(f'{{{name},"{name}"}},\n' for name, value in formats if name != 'VK_FORMAT_MAX_ENUM'))
print('Generated feature, limit and format fields from pinned header')
