
#ifndef PPM_H
#define PPM_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

// always assuming 256 color mode
typedef struct 
{
  unsigned char* buffer;
  int pxWidth;
  int pxHeight;

} PpmBuffer;

void ppmbuffer_save(const char* restrict fileName,const PpmBuffer* restrict buffer);
bool ppmbuffer_load_into(char* restrict path, PpmBuffer* restrict result);
bool ppmbuffer_same(const PpmBuffer* restrict abuffer,const PpmBuffer* restrict bbuffer);
int ppmbuffer_same_px(const PpmBuffer* restrict abuffer,const PpmBuffer* restrict bbuffer);
bool ppmbuffer_compare_combine(PpmBuffer* restrict abuffer, PpmBuffer* restrict bbuffer, PpmBuffer* restrict result);
void ppmbuffer_save_path_name(const char* restrict path,
		    const char* restrict fileName,
			 const PpmBuffer* restrict ppm_buffer);


static void mkdirs(const char* path) {
#ifdef _WIN32
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "if not exist \"%s\" mkdir \"%s\"", path, path);
    system(cmd);
#else
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "mkdir -p \"%s\"", path);
    system(cmd);
#endif
}

void ppmbuffer_save_path_name(const char* restrict path,
		    const char* restrict fileName,
		    const PpmBuffer* restrict ppm_buffer){
  char fullPath[4096];
  snprintf(fullPath, sizeof(fullPath), "%s/%s", path, fileName);
  mkdirs(path);
  ppmbuffer_save(fullPath, ppm_buffer);
}

void ppmbuffer_save(const char* restrict fileName,const PpmBuffer* restrict ppm_buffer){
  unsigned char* buffer = ppm_buffer->buffer;
  int widthPixel = ppm_buffer->pxWidth;
  int heightPixel =  ppm_buffer->pxHeight;
  
  FILE *fptr;
  fptr = fopen(fileName, "w");

  // note: assuming path is ensured
  if( fptr == NULL ) {
    printf("Failed to fopen at:%s\n",fileName);
    return;
  }
  
  fprintf(fptr, "P3\n");
  fprintf(fptr, "%d %d\n", widthPixel, heightPixel);
  fprintf(fptr, "255\n");

  for( int j=0; j < heightPixel; j++){
    for ( int i=0; i< widthPixel; i++){
      int pixel = (i + widthPixel * j) *3;
      fprintf(fptr, "%d %d %d ", buffer[pixel +0], buffer[pixel+1], buffer[pixel+2]);
    }
  }
  fclose(fptr);
}

bool ppmbuffer_load_into(char *path, PpmBuffer* result){
    char* fullPath = path;

  // Open the file
  FILE* file = fopen(fullPath, "rb");
  if (!file) {
    printf("Error: Could not open file %s\n", fullPath);
    return false;
  }
  
  // header
  char format[3];
  int maxColor;
  
  // (P3 or P6)
  fscanf(file, "%2s", format);
  if (format[0] != 'P' || (format[1] != '3' && format[1] != '6')) {
    printf("Error: Not a valid PPM file\n");
    fclose(file);
    return false;
  }
  
  // Skip comments
  char c = fgetc(file);
  while (c == '#') {
    while (c != '\n') c = fgetc(file);
    c = fgetc(file);
  }
  ungetc(c, file);
  
  // Read width and height
  int file_width;
  int file_height;
  fscanf(file, "%d %d", &file_width, &file_height);

  if( file_width != result->pxWidth || file_height != result->pxHeight){
    printf("Error: result/file width/height missmatch.\n");
    fclose(file);
    return false;
  }
  
  // Read max color value
  fscanf(file, "%d", &maxColor);

  if( result->buffer == NULL){
    printf("Error: result->buffer non allocaed.\n");
    fclose(file);
    return false;
  }

  // Read the pixel data
  if (format[1] == '6') {
    // P6 - Binary format
    fread(result->buffer, 1, result->pxWidth * result->pxHeight * 3, file);
  } else {
    // P3 - ASCII format
    int r, g, b;
    for (int i = 0; i < result->pxWidth * result->pxHeight; i++) {
      fscanf(file, "%d %d %d", &r, &g, &b);
      result->buffer[i * 3 + 0] = (unsigned char)r;
      result->buffer[i * 3 + 1] = (unsigned char)g;
      result->buffer[i * 3 + 2] = (unsigned char)b;
    }
  }
  
  fclose(file);
  return true;
}

bool ppmbuffer_same(const PpmBuffer* restrict abuffer,const PpmBuffer* restrict bbuffer){
    if (!abuffer || !bbuffer) {
        printf("Error: NULL pointer passed to SameImage\n");
        return false;
    }
    
    if (!abuffer->buffer || !bbuffer->buffer) {
        printf("Error: One or both buffers are NULL\n");
        return false;
    }

    if (abuffer->pxWidth != bbuffer->pxWidth || 
        abuffer->pxHeight != bbuffer->pxHeight) {
        printf("Image dimensions differ: (%dx%d) vs (%dx%d)\n", 
               abuffer->pxWidth, abuffer->pxHeight, 
               bbuffer->pxWidth, bbuffer->pxHeight);
        return false;
    }
    
    int pixelCount = abuffer->pxWidth * abuffer->pxHeight * 3;
    for (int i = 0; i < pixelCount; i++) {
        if (abuffer->buffer[i] != bbuffer->buffer[i]) {
            printf("Images differ at pixel %d (byte %d)\n", i / 3, i % 3);
            return false;
        }
    }
    
    return true;
}

int ppmbuffer_same_px(const PpmBuffer* restrict abuffer,const PpmBuffer* restrict bbuffer){
  int diff = 0;
    if (!abuffer || !bbuffer) {
        printf("Error: NULL pointer passed to SameImage\n");
        return -1;
    }
     
    if (!abuffer->buffer || !bbuffer->buffer) {
        printf("Error: One or both buffers are NULL\n");
        return -1;
    }

    if (abuffer->pxWidth != bbuffer->pxWidth || 
        abuffer->pxHeight != bbuffer->pxHeight) {
        printf("Image dimensions differ: (%dx%d) vs (%dx%d)\n", 
               abuffer->pxWidth, abuffer->pxHeight, 
               bbuffer->pxWidth, bbuffer->pxHeight);
        return -1;
    }
    
    int pixelCount = abuffer->pxWidth * abuffer->pxHeight * 3;
    for (int i = 0; i < pixelCount; i++) {
      if (abuffer->buffer[i] != bbuffer->buffer[i]) {
	diff ++;
      }
    }
    
    return diff;
}

bool ppmbuffer_compare_combine(PpmBuffer* abuffer, PpmBuffer* bbuffer, PpmBuffer* result){
  if(abuffer->pxWidth != bbuffer->pxWidth ||
     abuffer->pxHeight != bbuffer->pxHeight )
    {
      printf("Not Implemented: compare buffers of different dimensions.");
      return false;
    }

  if (result->buffer == NULL) {
    return false; // Memory was not provided
  }

  int width = abuffer->pxWidth;
  int height = abuffer->pxHeight;

  unsigned char* createdPixel;
  unsigned char* storedPixel;
  
  for (int j = 0; j < height; j++) {
    for (int i = 0; i < (width * 3); i++) {
      if (i < width) {
        // left - stored 
        int srcIndex = (j * width + i) * 3;
        int dstIndex = (j * result->pxWidth + i) * 3;
        result->buffer[dstIndex] = abuffer->buffer[srcIndex];
        result->buffer[dstIndex + 1] = abuffer->buffer[srcIndex + 1];
        result->buffer[dstIndex + 2] = abuffer->buffer[srcIndex + 2];
      }
      else if (i < (width * 2)) {
        // compare result:
        int offset = i - width;
        int srcIndex = (j * width + offset) * 3;
        int dstIndex = (j * result->pxWidth + i) * 3;
        
        createdPixel = &bbuffer->buffer[srcIndex];
        storedPixel = &abuffer->buffer[srcIndex];
        
        if (createdPixel[0] == storedPixel[0] && 
            createdPixel[1] == storedPixel[1] && 
            createdPixel[2] == storedPixel[2]) {

	  int color_value = createdPixel[0] + createdPixel[1] + createdPixel[2];
	  int gray  = color_value / 3; 

          result->buffer[dstIndex] = gray;
	  result->buffer[dstIndex + 1] = gray;
	  result->buffer[dstIndex + 2] = gray;
	  
        } else {
          // hilight resulterence
          result->buffer[dstIndex] = 255;
          result->buffer[dstIndex + 1] = 0;
          result->buffer[dstIndex + 2] = 0;
        }
      }
      else {
	// bbuffer - right
        int offset = i - width * 2;
        int srcIndex = (j * width + offset) * 3;
        int dstIndex = (j * result->pxWidth + i) * 3;
        result->buffer[dstIndex] = bbuffer->buffer[srcIndex];
        result->buffer[dstIndex + 1] = bbuffer->buffer[srcIndex + 1];
        result->buffer[dstIndex + 2] = bbuffer->buffer[srcIndex + 2];
      }
    }
  }


  return true;
}


#endif

#ifdef SIMD

#ifndef m128V3
#define m128V3

#include <immintrin.h>


static inline
__m128 m128_dot( const __m128 ax, const __m128 ay, const __m128 az,
	       const __m128 bx, const __m128 by, const __m128 bz)
{
  //  return a.x*b.x + a.y*b.y + a.z*b.z;
  return _mm_add_ps( _mm_add_ps( _mm_mul_ps(ax, bx),
				 _mm_mul_ps(ay, by)),
		     _mm_mul_ps(az, bz));
}

static inline
__m128 m128_len( const __m128 ax, const __m128 ay, const __m128 az)
{
 __m128 sum = _mm_add_ps( _mm_add_ps( _mm_mul_ps(ax, ax),
				 _mm_mul_ps(ay, ay)),
		     _mm_mul_ps(az, az));
  return _mm_sqrt_ps(sum);
}

static inline
float m128_reduce( const __m128 a, const __m128 b)
{
    __m128 sum = _mm_hadd_ps(a, b);
    sum = _mm_hadd_ps(sum, sum);
    return _mm_cvtss_f32( sum);
}

#endif  // m128V3
#endif  // SIMD


#ifndef V3_H
#define V3_H

// ffast-math ?
#define _USE_MATH_DEFINES
#include <math.h>

typedef struct{
  float x;
  float y;
  float z;
} V3;

static inline
V3 v3_negate(V3 v){
  v.x=-v.x;
  v.y=-v.y;
  v.z=-v.z;
  return v;
}

static inline
float v3_dot(const V3 a,const V3 b){
  return a.x*b.x + a.y*b.y + a.z*b.z;
}

static inline
float v3_len(const V3 v){
  return sqrtf(v.x*v.x + v.y*v.y + v.z*v.z);
}

static inline
void v3_add_ref(V3* const a,const V3* b){
  a->x +=b->x;
  a->y +=b->y;
  a->z +=b->z;
}

static inline
V3 v3_sub(const V3 a,const V3 b){
  return (V3){a.x-b.x, a.y - b.y, a.z-b.z};
}

static inline 
void v3_scale(V3* v, const float scale){
  v->x *= scale;
  v->y *= scale;
  v->z *= scale;
}

static inline 
void v3_scale_v3(V3* v, const V3* scale){
  v->x *= scale->x;
  v->y *= scale->y;
  v->z *= scale->z;
}

#endif

#ifndef COLOR_BUFFER_H
#define COLOR_BUFFER_H
typedef struct{
  float* x;
  float* y;
  float* z;
  size_t count;
} ColorBuffer;
#endif

#ifndef SPHERE_BUFFER_H
#define SPHERE_BUFFER_H
typedef struct{ 
  float* x;
  float* y;
  float* z;
  float* r;
  float* g;
  float* b;
  float* specular;
  float* reflective;
  float* rr;

  size_t count;  
} SphereBuffer;
#endif

#ifndef LIGHT_BUFFER_H
#define LIGHT_BUFFER_H
typedef struct{
  float* ambient_intensity;
  size_t ambient_count;

  float* point_x;
  float* point_y;
  float* point_z;
  float* point_intensity;
  size_t point_count;
 
  float* dir_x;
  float* dir_y;
  float* dir_z;
  float* dir_intensity;
  size_t dir_count;
  
} LightBuffer;
#endif

#ifndef DIRECTION_BUFFER_H
#define DIRECTION_BUFFER_H
typedef struct{
  float* x;
  float* y;
  float* z;
  size_t count;
} DirectionBuffer;
#endif

#ifndef UTILITY_H
#define UTILITY_H

#define ARRAY_SIZE(arr)(sizeof(arr)/sizeof((arr)[0]))
#define BIG_NUMBER 9e10
#define EPSILON 0.001f

#endif


#ifndef RAY_H
#define RAY_H

#include <stddef.h>

typedef struct{
  V3 position;
  float radius;
  V3 color;
  float specular;
  float reflective;
  float _rr; // r*r pre-storing
} Sphere;

typedef struct{
  float t1;
  float t2;
  const Sphere* sphere;
} RaySphereIntersection;

static inline void ReflectRay(const V3 N,const V3 R,V3* const restrict result);
RaySphereIntersection intersectRaySphere(const V3 O, const V3 D,const Sphere* restrict sphere);
RaySphereIntersection intersectRaySphereClosest(const V3 O, const V3 D, const float t_min,
						const float t_max,const  Sphere* restrict spheres,
						const int sphereCount);

#ifdef SIMD
RaySphereIntersection intersectRaySphereBatched(const V3 O,
						const DirectionBuffer directionBuffer,
						const size_t startAt,
						const SphereBuffer sphereBuffer,	       
						float t_min, float t_max,
						const Sphere* spheres);
#endif 


static inline void ReflectRay(const V3 N,const V3 R,V3* const restrict result){
  const float twoNDotl = 2*v3_dot(R,N);
  result->x = twoNDotl*N.x-R.x;
  result->y = twoNDotl*N.y-R.y;
  result->z = twoNDotl*N.z-R.z;
}


RaySphereIntersection intersectRaySphere(const V3 O, const V3 D,const Sphere* restrict sphere){
  RaySphereIntersection result = {0};
  float rr = sphere->_rr;
  const float cx = sphere->position.x;
  const float cy = sphere->position.y;
  const float cz = sphere->position.z;
  const float ocx = O.x - cx;
  const float ocy = O.y - cy;
  const float ocz = O.z - cz;
  
  const float dx = D.x,
    dy = D.y,
    dz = D.z;
  const float a = dx*dx + dy*dy + dz*dz;  
  const float b = 2.0f * (ocx*dx + ocy*dy + ocz*dz);
  const float c = ocx*ocx + ocy*ocy + ocz*ocz - rr;
  
  float discriminant = b*b - 4*a*c;
  if( discriminant < 0 )
    {
      return result;
    }  
  const float sqrtDiscriminant = sqrtf(discriminant);
  const float inv_2a = 1.0f / ( 2.0f * a);
  const float center = -b * inv_2a;
  const float offset = sqrtDiscriminant * inv_2a;
  result.t1 = center + offset;
  result.t2 = center - offset;

  return result;
}


#ifdef SIMD

RaySphereIntersection intersectRaySphereBatched(const V3 O,
						const DirectionBuffer directionBuffer,
						const size_t startAt,
						const SphereBuffer sphereBuffer,
						float t_min, float t_max,
						const Sphere* spheres){// tood: why s here? 
  
  
  // RESULTS
  float r1_vals[4];
  float indices_vals[4];
  // RESULTS

  __m128 tmp_x;
  __m128 tmp_y;
  __m128 tmp_z;
 
  RaySphereIntersection result = {0};
 
  __m128 hit_mask = _mm_setzero_ps();

  __m128 indices_batch = _mm_setr_ps(0.0f, 1.0f, 2.0f, 3.0f);
  __m128 r_batch = _mm_setzero_ps();

  const __m128 big = _mm_set1_ps(BIG_NUMBER);
  const __m128 zero = _mm_setzero_ps();
  const __m128 min_gate = _mm_set1_ps(t_min);
  const __m128 max_gate = _mm_set1_ps(t_max);

  __m128 r = big;
  __m128 indices = big;  

  // this will be removed if batch per sphere will be converted
  // to batch per direction
  const __m128 dx = _mm_set1_ps(directionBuffer.x[startAt]);
  const __m128 dy = _mm_set1_ps(directionBuffer.y[startAt]);
  const __m128 dz = _mm_set1_ps(directionBuffer.z[startAt]);
  
  const __m128 a = _mm_add_ps(_mm_add_ps(_mm_mul_ps(dx,dx), _mm_mul_ps(dy,dy)),
			      _mm_mul_ps(dz,dz));
  const __m128 inv_2a = _mm_div_ps(_mm_set1_ps(1.0f), _mm_add_ps(a, a));

  const __m128 ox = _mm_set1_ps(O.x); // load scalar
  const __m128 oy = _mm_set1_ps(O.y);
  const __m128 oz = _mm_set1_ps(O.z);
  
  for ( size_t sphereBatchOffset = 0; sphereBatchOffset < sphereBuffer.count; sphereBatchOffset+=4)
    {
      // alterative seems to be worse:
      /* indices_batch =  _mm_add_ps(indices_batch, one) */
      // would end up more confusing since
      // - needs to be at the end of the cycle ( easy to loose )
      indices_batch = _mm_setr_ps(sphereBatchOffset+0, sphereBatchOffset+1,
                            sphereBatchOffset+2, sphereBatchOffset+3);


      
      tmp_x = _mm_load_ps(sphereBuffer.x+sphereBatchOffset); //load 4 floats
      tmp_y = _mm_load_ps(sphereBuffer.y+sphereBatchOffset);
      tmp_z = _mm_load_ps(sphereBuffer.z+sphereBatchOffset);

      __m128 ocx = _mm_sub_ps(ox, tmp_x);
      __m128 ocy = _mm_sub_ps(oy, tmp_y);
      __m128 ocz = _mm_sub_ps(oz, tmp_z);

      /* const float b = 2.0f * (ocx*dx + ocy*dy + ocz*dz); */
      __m128 b = _mm_add_ps(_mm_add_ps(_mm_mul_ps(dx, ocx), _mm_mul_ps(dy, ocy)),
			    _mm_mul_ps(dz, ocz));
      b = _mm_add_ps(b, b);
      
  
      /* const float c = ocx*ocx + ocy*ocy + ocz*ocz - rr; */
      ocx = _mm_mul_ps(ocx, ocx);
      ocy = _mm_mul_ps(ocy, ocy);
      ocz = _mm_mul_ps(ocz, ocz);

      tmp_x = _mm_load_ps(sphereBuffer.rr + sphereBatchOffset);
  
      //  const float c = ocx*ocx + ocy*ocy + ocz*ocz - rr;
      __m128 c = _mm_add_ps(_mm_add_ps(ocx, ocy ), ocz);
      // rr
      c = _mm_sub_ps(c, tmp_x);
  
      ///////////
      // float discriminant = b*b - 4*a*c;
      __m128 disc = _mm_sub_ps(
			       _mm_mul_ps(b,b),
			       _mm_mul_ps(
					  _mm_mul_ps(a,c),
					  _mm_set1_ps(4)
					  )
			       ); 
 
      // cmpge
      // a <= b ? 0xFF : 0
      // disc < 0 ? 0xFF : 0
      hit_mask = _mm_cmplt_ps(disc, zero); 

      disc = _mm_sqrt_ps(disc);

      __m128 center = _mm_mul_ps(_mm_sub_ps(zero, b), inv_2a);
      __m128 offset = _mm_mul_ps(disc, inv_2a);

      __m128 r1 = _mm_add_ps(center, offset);
      __m128 r2 = _mm_sub_ps(center, offset);

      r_batch= _mm_min_ps(r1, r2);
      _mm_storeu_ps(r1_vals, r_batch);
     
      // reduciton and checks
      // 0 - hit 0xFF - miss
      // this will lead to final min check against existing results
      
      // r_batch distances
      // max_gate cutoff
      // cmplt a > b ? 0xff : 0
      // 0 - hit 0xFF - miss
      __m128 max_mask = _mm_cmpgt_ps(r_batch , max_gate);
      
      // min_mask = r_batch < min_gate
      // 0 - hit 0xFF - miss
      __m128 min_mask = _mm_cmplt_ps(r_batch , min_gate);

      // update desc hit_mask = max_mask & min_mask
      // desc 0 for hit, 0xFF for miss
      // masc 0 for hit, 0xFF for miss
      //    0 ff 
      //0   0 ff
      //ff ff ff
      hit_mask = _mm_or_ps(hit_mask, max_mask);
      hit_mask = _mm_or_ps(hit_mask, min_mask);

      // r_batch
      // distance values
      // hit mask 0 for hit, 0xFF for miss
      // result distace for hit, 0xFF for miss

      // r_batch = _mm_and_ps(r_batch, hit_mask);
      r_batch = _mm_or_ps(
			  _mm_andnot_ps(hit_mask, r_batch),  
			  _mm_and_ps(hit_mask, big)         
			  );

      /* indices_batch = _mm_and_ps(indices_batch, hit_mask); */  
      indices_batch = _mm_or_ps(
				_mm_andnot_ps(hit_mask, indices_batch),  
				_mm_and_ps(hit_mask, big)                
				);
      __m128 better_mask = _mm_cmplt_ps(r_batch, r);

      // renew if required
      r = _mm_or_ps(_mm_and_ps(better_mask, r_batch),
		    _mm_andnot_ps(better_mask, r));

      indices = _mm_or_ps(_mm_and_ps(better_mask, indices_batch),
			  _mm_andnot_ps(better_mask, indices));
    }

  _mm_storeu_ps(r1_vals, r);
  _mm_storeu_ps(indices_vals, indices);
  
  // Initialize results
  float closest_t = BIG_NUMBER;
  int closest_sphere_idx = -1;
      
  for (int i = 0; i < 4; i++) {
    if (r1_vals[i] < closest_t) {
      closest_t = r1_vals[i];
      closest_sphere_idx = indices_vals[i];
    }
  }
  
  if (closest_sphere_idx >= 0 && closest_t < BIG_NUMBER) {
    result.t1 = closest_t;
    result.sphere = &spheres[closest_sphere_idx];
  }

  return result;
}

#endif

RaySphereIntersection intersectRaySphereClosest(const V3 O, const V3 D, const float t_min,
						const float t_max,const  Sphere* restrict spheres,
						const int sphereCount){
  RaySphereIntersection  result = {0};

  float closest_t = BIG_NUMBER;
  const Sphere* closest_sphere = NULL;

  RaySphereIntersection hit;
  for ( int i=0; i< sphereCount; i++){
    const Sphere* current = spheres+i;
    hit = intersectRaySphere( O, D, current );

    if( hit.t1 > t_min && hit.t1 < t_max && hit.t1 < closest_t){
      closest_t = hit.t1;
      closest_sphere = current;
    }

    if( hit.t2 > t_min && hit.t2 < t_max && hit.t2 < closest_t){
      closest_t = hit.t2;
      closest_sphere = current;
    } 

  }


  result.t1 = closest_t;
  result.sphere = closest_sphere;
  return result;
}

#endif


#ifndef TRACER_H
#define TRACER_H

/* static const V3 DEFAULT_COLOR = {0,0,0}; */
#define DEFAULT_COLOR ((V3){0.0f,0.0f,0.0f})

typedef enum {LIGHT_AMBIENT, LIGHT_POINT, LIGHT_DIRECTIONAL} LIGHT_TYPE;

typedef struct{
  LIGHT_TYPE type;
  float intensity;
  V3 position;
} Light;

typedef struct{
  int width;
  int height;
  int size;
  unsigned char* start;
} Buffer;

// centered zero
typedef struct{
  int top;
  int bot;
  int left;
  int right;
} Region;

typedef struct {
    int components;
    int alpha_offset;  // -1 if no alpha
    int r_offset;
    int g_offset;
    int b_offset;
} PixelLayout;

typedef struct {
  V3 position;
  V3 direction;
  V3 viewportSize;
  float projectionPlane;
} Camera;

typedef struct {
    float x[4];
    float y[4];
    float z[4];
} Lanes4F;

Lanes4F shadow_dirs;

static const PixelLayout PIXEL_LAYOUT_RGB = {3, -1, 0, 1, 2};
static const PixelLayout PIXEL_LAYOUT_BGR = {3, -1, 2, 1, 0};
static const PixelLayout PIXEL_LAYOUT_RGBA = {4, 3, 0, 1, 2};
static const PixelLayout PIXEL_LAYOUT_BGRA = {4, 3, 2, 1, 0};


float ComputeLighting(V3 P, V3 N, V3 View, float s,
		      const Sphere* spheres, int sphereCount,
		      Light* lights, int lightCount);


V3 traceRay( V3 O, V3 D, float t_min, float t_max, int recursion_depth,
	     const Sphere* spheres, int sphereCount,
	     Light* lights, int lightCount);

V3 traceRayDepth( V3 O, V3 D, float t_min, float t_max, int recursion_depth,
		  const Sphere* spheres, int sphereCount,
		  Light* lights, int lightCount);

void  traceRayBatchDepthPass(V3 O, DirectionBuffer* directionsBuffer, float t_min, float t_max, int recursion_depth,
			   const Sphere* spheres, int sphereCount,
			   Light* lights, int lightCount,
			   unsigned char* out
		      );

void swizzle( unsigned char* const source,
	     unsigned char* const target,
	     const int pixelCount,
	     const int targetBufferColorComponents,
	     const PixelLayout targetLayout);

#ifdef SIMD
float ComputeLightingBatch(V3 P, V3 N, V3 View, float s,
			   const Sphere* spheres,
			   const SphereBuffer sphereBuffer,
			   const LightBuffer lightbuffer
			   );

V3 traceRayBatch(
		   V3 O, V3 D, float t_min, float t_max,
		   const Sphere* spheres, int sphereCount,
		   Light* lights, int lightCount,

		   const V3 Origin,
		   const DirectionBuffer directionBuffer,
		   const size_t startAt,const size_t batchSize,
		   const int recursion_depth_2,
		   const SphereBuffer sphereBuffer,
		   const LightBuffer lightbuffer
		   );


V3 traceRayBatchDepth(
		      V3 O, float t_min, float t_max, 
		      const Sphere* spheres,		  
		      const DirectionBuffer directionBuffer,
		      const size_t startAt, 
		      const SphereBuffer sphereBuffer
		      );

#endif


void setPixelTexture(float x, float y, V3 color, Buffer *buffer);
void setPixelCanvas(float x, float y, V3 color, Buffer *buffer);
void fillRegion
( Region region, Camera camera,
  Buffer buffer,PixelLayout layout,
  float t_min, float t_max, int recursion_depth,
  Sphere* spheres, int sphereCount,
  Light* lights, int lightCount);

void fillRegionDepth( Region region, Camera camera,
  Buffer buffer,PixelLayout layout,
  float t_min, float t_max, int recursion_depth,
  Sphere* restrict spheres, int sphereCount,
  Light* restrict lights, int lightCount);

void packLightBuffer(LightBuffer* lightBuffer, int lightCount, Light* restrict lights);

#ifdef SIMD

static inline float shade_one_light_batch(
					  __m128 light_buffer,
					  __m128 Lx,
					  __m128 Ly,
					  __m128 Lz,
					  __m128 Nx,
					  __m128 Ny,
					  __m128 Nz,
					  /* __m128 Vx, */
					  /* __m128 Vy, */
					  /* __m128 Vz, */
					  __m128 N_len_batch
					  /* float specular, */
					  /* float* tmp_floats */
					  )					  

{
  __m128 zero = _mm_setzero_ps();
  float intensity = 0;
  __m128 L_len_batch ;

  /* // DIFFUSE */        
  /* float nDotl = v3_dot( N, L); */
  /* if ( nDotl > 0 ){ */
  /*   intensity += l->intensity * nDotl / (N_len * v3_len(L)) ; */
  /* } */
  __m128 dot =
    _mm_add_ps(
	       _mm_add_ps(
			  _mm_mul_ps(Nx,Lx),
			  _mm_mul_ps(Ny,Ly)),
	       _mm_mul_ps(Nz,Lz));

  // positive tmp > 0 or 0
  __m128 positive_dot = _mm_max_ps(dot, zero);

  L_len_batch =
    _mm_sqrt_ps(
		_mm_add_ps(
			   _mm_add_ps(
				      _mm_mul_ps(Lx,Lx),
				      _mm_mul_ps(Ly,Ly)),
			   _mm_mul_ps(Lz,Lz)));

  __m128 denom = _mm_mul_ps(N_len_batch, L_len_batch);

  // Add small epsilon to avoid division by zero
  __m128 epsilon = _mm_set1_ps(1e-6f);
  denom = _mm_max_ps(denom, epsilon);  // Ensure denom >= epsilon

  __m128 intensity_batch = _mm_div_ps(
				      _mm_mul_ps(light_buffer, positive_dot),
				      denom
				      );
  __m128 sum = _mm_hadd_ps(intensity_batch, intensity_batch);
  sum = _mm_hadd_ps(sum, sum);
  intensity += _mm_cvtss_f32(sum);

  // todo: expand to specular 

    return intensity;
}

float ComputeLightingBatch(V3 P, V3 N, V3 View, float specular,
			   const Sphere* spheres,
			   // const float t_min_2,const float t_max_2,const int recursion_depth_2,
			   const SphereBuffer sphereBuffer,
			   const LightBuffer lightbuffer
			   ){

  float intensity = 0.0;

  float N_len = v3_len(N);

  __m128 Vx = _mm_set1_ps(View.x);
  __m128 Vy = _mm_set1_ps(View.y);
  __m128 Vz = _mm_set1_ps(View.z);

  // using tmp value - shadow_dirs, reuse in this method
  // bad practice
  DirectionBuffer lightDirectionBuffer ={0};
  lightDirectionBuffer.count = 1;
  lightDirectionBuffer.x = shadow_dirs.x;
  lightDirectionBuffer.y = shadow_dirs.y;
  lightDirectionBuffer.z = shadow_dirs.z;


#ifdef _AMBIENT
  // debug
  float r1_vals[4];
#endif

  
  __m128 light_buffer;
  for ( size_t light_offset =0; light_offset< lightbuffer.ambient_count; light_offset+=4){
    light_buffer = _mm_load_ps(lightbuffer.ambient_intensity + light_offset);
    
    // horizontal
    __m128 sum = _mm_hadd_ps(light_buffer,light_buffer);    // [1+2, 3+4, 1+2, 3+4]

    // horizontal
    sum = _mm_hadd_ps(sum,sum);    // [1+2+3+4,1+2+3+4,1+2+3+4,1+2+3+4]
    intensity +=  _mm_cvtss_f32(sum);
  }


  /* // POINT */
  __m128 Px = _mm_set1_ps(P.x);
  __m128 Py = _mm_set1_ps(P.y);
  __m128 Pz = _mm_set1_ps(P.z);
  __m128 N_len_batch = _mm_set1_ps(N_len);
  __m128 Lx,Ly,Lz;
  
  __m128 Nx = _mm_set1_ps(N.x);
  __m128 Ny = _mm_set1_ps(N.y);
  __m128 Nz = _mm_set1_ps(N.z);

  __m128 zero = _mm_setzero_ps();

  float t_max = 1;
  float tmp_floats[4];
  for ( size_t light_offset =0; light_offset< lightbuffer.point_count ; light_offset+=4){
    
    light_buffer = _mm_load_ps(lightbuffer.point_intensity + light_offset);    

    Lx = _mm_load_ps(lightbuffer.point_x + light_offset);
    Ly = _mm_load_ps(lightbuffer.point_y + light_offset);
    Lz = _mm_load_ps(lightbuffer.point_z + light_offset);

    //L = v3_sub(l->position, P);
    Lx = _mm_sub_ps(Lx, Px);
    Ly = _mm_sub_ps(Ly, Py);
    Lz = _mm_sub_ps(Lz, Pz);

    _mm_storeu_ps(shadow_dirs.x, Lx);
    _mm_storeu_ps(shadow_dirs.y, Ly);
    _mm_storeu_ps(shadow_dirs.z, Lz);
    
    // todo consider increasing
    // lightDirectionBuffer.count = 1;

    
    RaySphereIntersection intersection = intersectRaySphereBatched(P,
								   lightDirectionBuffer,
								   0,//startAt,
								   sphereBuffer,
								   EPSILON,  t_max,
		 						   spheres);
    if( intersection.sphere != NULL ){
      continue;
    }

    // diffuse 
    intensity += shade_one_light_batch( light_buffer,
					Lx, Ly, Lz,
					Nx, Ny, Nz,
					/* Vx, Vy, Vz, */ // for:specular
					N_len_batch
					// specular vlaue 
					/* tmp_floats */
					);
    
    if ( specular!= -1) {
      __m128 twoNdot = m128_dot( Nx, Ny, Nz,
			  Lx, Ly, Lz);
      twoNdot = _mm_mul_ps(twoNdot, _mm_set1_ps(2.0));
	  
      __m128 reflectedX = _mm_mul_ps(twoNdot,Nx);
      reflectedX = _mm_sub_ps(reflectedX,Lx);
      
      __m128 reflectedY = _mm_mul_ps(twoNdot,Ny);
      reflectedY = _mm_sub_ps(reflectedY,Ly);
      
      __m128 reflectedZ = _mm_mul_ps(twoNdot,Nz);
      reflectedZ = _mm_sub_ps(reflectedZ,Lz);

      /*float rDotV = v3_dot( Reflection, View); */
      __m128 rdotM128 = m128_dot(reflectedX, reflectedY, reflectedZ,
				Vx,Vy,Vz);
      __m128 rdotM128positive = _mm_max_ps(rdotM128, zero);

      __m128 denom = _mm_mul_ps( m128_len( reflectedX, reflectedY, reflectedZ),
				 m128_len(Vx,Vy,Vz));

      // Add small epsilon to avoid division by zero
      __m128 epsilon = _mm_set1_ps(1e-6f);
      denom = _mm_max_ps(denom, epsilon);  // Ensure denom >= epsilon

      __m128 intensity_batch = _mm_div_ps(
					  rdotM128positive,
					  denom
					  );

      _mm_storeu_ps(tmp_floats, intensity_batch);

      for( int i =0; i< 4; i++){
		intensity +=
		  *(lightbuffer.point_intensity + light_offset + i) * powf(tmp_floats[i], specular);
      }
    }    
  }

  // LIGHT_DIRECTION
  // SIMILAR TO POINT
  // TODO: unite
  t_max = BIG_NUMBER;
    for ( size_t light_offset =0; light_offset< lightbuffer.dir_count; light_offset+=4){
    light_buffer = _mm_load_ps(lightbuffer.dir_intensity + light_offset);

    Lx = _mm_load_ps(lightbuffer.dir_x + light_offset);
    Ly = _mm_load_ps(lightbuffer.dir_y + light_offset);
    Lz = _mm_load_ps(lightbuffer.dir_z + light_offset);

    // todo consider increasing
    // lightDirectionBuffer.count = 1;

    _mm_storeu_ps(shadow_dirs.x, Lx);
    _mm_storeu_ps(shadow_dirs.y, Ly);
    _mm_storeu_ps(shadow_dirs.z, Lz);
    
    RaySphereIntersection intersection = intersectRaySphereBatched(P,
								   lightDirectionBuffer,
								   0,//startAt,
								   sphereBuffer,
								   EPSILON,  t_max,
		 						   spheres);
    if( intersection.sphere != NULL ){
      continue;
    }

    intensity += shade_one_light_batch( light_buffer,
					Lx, Ly, Lz,
					Nx, Ny, Nz,
					/* Vx, Vy, Vz, */ // for:specular
					N_len_batch
					// specular vlaue 
					/* tmp_floats */
					);
    /* /\* // DIFFUSE *\/         */
    /* /\* float nDotl = v3_dot( N, L); *\/ */
    /* /\* if ( nDotl > 0 ){ *\/ */
    /* /\*   intensity += l->intensity * nDotl / (N_len * v3_len(L)) ; *\/ */
    /* /\* } *\/ */
    /* __m128 dot = */
    /*   _mm_add_ps( */
    /* 		 _mm_add_ps( */
    /* 			    _mm_mul_ps(Nx,Lx), */
    /* 			    _mm_mul_ps(Ny,Ly)), */
    /* 		 _mm_mul_ps(Nz,Lz)); */

    /* // positive tmp > 0 or 0 */
    /* __m128 positive_dot = _mm_max_ps(dot, zero); */

    /* L_len_batch = */
    /*   _mm_sqrt_ps( */
    /* 		  _mm_add_ps( */
    /* 			     _mm_add_ps( */
    /* 					_mm_mul_ps(Lx,Lx), */
    /* 					_mm_mul_ps(Ly,Ly)), */
    /* 			     _mm_mul_ps(Lz,Lz))); */

    /* __m128 denom = _mm_mul_ps(N_len_batch, L_len_batch); */

    /* // Add small epsilon to avoid division by zero */
    /* __m128 epsilon = _mm_set1_ps(1e-6f); */
    /* denom = _mm_max_ps(denom, epsilon);  // Ensure denom >= epsilon */

    /* __m128 intensity_batch = _mm_div_ps( */
    /* 				       _mm_mul_ps(light_buffer, positive_dot), */
    /* 				       denom */
    /* 				       ); */
    /* __m128 sum = _mm_hadd_ps(intensity_batch, intensity_batch); */
    /* sum = _mm_hadd_ps(sum, sum); */
    /* intensity += _mm_cvtss_f32(sum); */
    
    if ( specular != -1) {
      __m128 twoNdot = m128_dot( Nx, Ny, Nz,
			  Lx, Ly, Lz);
      twoNdot = _mm_mul_ps(twoNdot, _mm_set1_ps(2.0));
	  
      __m128 reflectedX = _mm_mul_ps(twoNdot,Nx);
      reflectedX = _mm_sub_ps(reflectedX,Lx);
      
      __m128 reflectedY = _mm_mul_ps(twoNdot,Ny);
      reflectedY = _mm_sub_ps(reflectedY,Ly);
      
      __m128 reflectedZ = _mm_mul_ps(twoNdot,Nz);
      reflectedZ = _mm_sub_ps(reflectedZ,Lz);


      /*float rDotV = v3_dot( Reflection, View); */
      //Vx,Vy,vz
      __m128 rdotM128 = m128_dot(reflectedX, reflectedY, reflectedZ,
				Vx,Vy,Vz);
      __m128 rdotM128positive = _mm_max_ps(rdotM128, zero);

      __m128 denom = _mm_mul_ps( m128_len( reflectedX, reflectedY, reflectedZ),
				 m128_len(Vx,Vy,Vz));

      // Add small epsilon to avoid division by zero
      __m128 epsilon = _mm_set1_ps(1e-6f);
      denom = _mm_max_ps(denom, epsilon);  // Ensure denom >= epsilon

      __m128 intensity_batch = _mm_div_ps(
					  rdotM128positive,
					  denom
					  );

      _mm_storeu_ps(tmp_floats, intensity_batch);

      for( int i =0; i< 4; i++){
	intensity += *(lightbuffer.dir_intensity + light_offset + i) * powf(tmp_floats[i]
									    ,specular);
      }
    }    
  }

  return intensity;
}
#endif

float ComputeLighting(V3 P, V3 N, V3 View, float s,
		      const Sphere* spheres, int sphereCount,
		      Light* lights, int lightCount){
  float intensity = 0.0;
  V3 L;
  V3 Reflection;

  float N_len = v3_len(N);
  float View_len = v3_len(View);

  for( int i =0; i< lightCount; i++){
    Light* l = lights+i;

    if (l->type == LIGHT_AMBIENT){
      intensity += l->intensity;
      continue;
    }

    float t_max;
    if ( l->type == LIGHT_POINT ){
      L = v3_sub(l->position, P);
      t_max = 1;
    } else { // DIRECTIONAL
      L = l->position;
      t_max = BIG_NUMBER;
    }

    RaySphereIntersection intersection = intersectRaySphereClosest(P, L, EPSILON, t_max, spheres, sphereCount);
    if( intersection.sphere != NULL ){
      continue;
    }

    // DIFFUSE
    float nDotl = v3_dot( N, L);
    if ( nDotl > 0 ){
      intensity += l->intensity * nDotl / (N_len * v3_len(L)) ;
    }

    // SPECULAR
    if ( s != -1){
      ReflectRay(N,L,&Reflection);
      
      float rDotV = v3_dot( Reflection, View);
      if (rDotV >0){
	intensity += l->intensity * powf( rDotV / (v3_len(Reflection) * View_len), s );
      }
    }
    
  }
  return intensity;
}

// todo: scene description
 V3 traceRay( V3 O, V3 D, float t_min, float t_max, int recursion_depth,
	     const Sphere* spheres, int sphereCount,
	     Light* lights, int lightCount){
  float closest_t = BIG_NUMBER;
  const Sphere *closestSphere = NULL;
  
  RaySphereIntersection intersection = intersectRaySphereClosest(O, D, t_min, t_max, spheres, sphereCount);
  closestSphere = intersection.sphere;
  closest_t = intersection.t1;


  if( closestSphere == NULL ){
    return DEFAULT_COLOR;
  }
  
  // no light
  if(lightCount == 0){
    return closestSphere->color;
  }
  
  // Lit
  V3 P;
  P.x = O.x + closest_t * D.x;
  P.y = O.y + closest_t * D.y;
  P.z = O.z + closest_t * D.z;

  V3 N;
  N.x = P.x - closestSphere->position.x;
  N.y = P.y - closestSphere->position.y;
  N.z = P.z - closestSphere->position.z;;

  V3 local_color = closestSphere->color;

  V3 v = v3_negate(D);
  // v from object to camera = -D from camera to object
  float light = ComputeLighting(P,N,v,closestSphere->specular, spheres, sphereCount, lights, lightCount);

  local_color.x *= light;
  local_color.y *= light;
  local_color.z *= light;

  float reflective = closestSphere->reflective;
  if ( recursion_depth <= 0 || reflective <=0 ){
    return local_color;
  }

  // -D
  V3 R = {0}; 
  ReflectRay(N,v,&R);
  V3 reflected_color = traceRay(P, R, EPSILON, BIG_NUMBER, recursion_depth-1, spheres, sphereCount, lights, lightCount);
  V3 result;
  result.x = local_color.x*(1-reflective) + reflected_color.x*reflective;
  result.y = local_color.y*(1-reflective) + reflected_color.y*reflective;
  result.z = local_color.z*(1-reflective) + reflected_color.z*reflective;
  
  return result;
}

 V3 traceRayDepth( V3 O, V3 D, float t_min, float t_max, int recursion_depth,
	     const Sphere* spheres, int sphereCount,
	     Light* lights, int lightCount){
   (void)lights;
   (void)lightCount;
   (void)recursion_depth;
    

   const Sphere *closestSphere = NULL;
  
   RaySphereIntersection intersection = intersectRaySphereClosest(O, D, t_min, t_max, spheres, sphereCount);
   /* float closest_t = BIG_NUMBER; */
   closestSphere = intersection.sphere;
   /* closest_t = intersection.t1; */


   if( closestSphere == NULL ){
     return DEFAULT_COLOR;
   }

   return closestSphere->color;
 }

void traceRayDepthPass( V3 O, DirectionBuffer* directionsBuffer,
		       float t_min, float t_max,
		       int recursion_depth,
		       const Sphere* spheres, int sphereCount,
		       Light* lights, int lightCount,
		       unsigned char* out
		       
		      /* V3 O, V3 D, float t_min, float t_max, int recursion_depth, */
		      /* const Sphere* spheres, int sphereCount, */
		      /* Light* lights, int lightCount, */
		      /* const char* out */
		      ){
  (void)lights;
  (void)lightCount;
  (void)recursion_depth;

  const Sphere *closestSphere = NULL;

  size_t directions = directionsBuffer->count;
  V3 color = {0};
  V3 D  = {0};
  
  for ( size_t index = 0; index< directions; index++){
    D.x = *(directionsBuffer->x + index);
    D.y = *(directionsBuffer->y + index);
    D.z = *(directionsBuffer->z + index);
    
    RaySphereIntersection intersection = intersectRaySphereClosest(O, D, t_min, t_max, spheres, sphereCount);
    closestSphere = intersection.sphere;

    if( closestSphere == NULL ){
      color = DEFAULT_COLOR;
    } else {
      color = closestSphere->color;
    }

    // targetBufferColorComponents;
    int byteOffset = index * 3;
    out[byteOffset + 0] = color.x;
    out[byteOffset + 1] = color.y;
    out[byteOffset + 2] = color.z;   
  }

  return ;
}

void swizzle( unsigned char* const restrict source,
	     unsigned char* const restrict target,
	     const int pixelCount,
	     const int targetBufferColorComponents,
	     const PixelLayout targetLayout){
  for ( int index = 0; index < pixelCount; index++)
    {
      const int sourceOffseet = index *3;
      const int byteOffset = index * targetBufferColorComponents;
    
      target[byteOffset + targetLayout.r_offset] = source[sourceOffseet + 0];
      target[byteOffset + targetLayout.g_offset] = source[sourceOffseet + 1];
      target[byteOffset + targetLayout.b_offset] = source[sourceOffseet + 2];

      if ( targetBufferColorComponents >3 ) {
	target[byteOffset + targetLayout.alpha_offset] = (unsigned char)255.0;
      }
    }
  return;
}

#ifdef SIMD
V3 traceRayBatch(
		   V3 O, V3 D, float t_min, float t_max,
		   const Sphere* spheres, int sphereCount,
		   Light* lights, int lightCount,

		   const V3 Origin,
		   const DirectionBuffer directionBuffer,

		   const size_t startAt, const size_t batchSize,
		   const int recursion_depth,
		   const SphereBuffer sphereBuffer,
		   const LightBuffer lightBuffer
		   // todo: consider
		   //		   ,ColorBuffer* const result
		   ){

  //todo: remove after batch is implemented
  (void)batchSize;
  
  float closest_t = BIG_NUMBER;
  const Sphere *closestSphere = NULL;

  // scalar version vs simd
  /* RaySphereIntersection intersection = intersectRaySphereClosest(O, D, t_min, t_max, spheres, sphereCount); */
  RaySphereIntersection intersection = intersectRaySphereBatched(O,
								 directionBuffer,
								 startAt,
								 sphereBuffer,
								 t_min,  t_max,
								 spheres);    
  closestSphere = intersection.sphere;
  closest_t = intersection.t1;


  if( closestSphere == NULL ){
    return DEFAULT_COLOR;
  }
  
  // no light
  if(lightCount == 0){
    return closestSphere->color;
  }
  
  // Lit
  V3 P;
  P.x = O.x + closest_t * D.x;
  P.y = O.y + closest_t * D.y;
  P.z = O.z + closest_t * D.z;

  V3 N;
  N.x = P.x - closestSphere->position.x;
  N.y = P.y - closestSphere->position.y;
  N.z = P.z - closestSphere->position.z;

  V3 local_color = closestSphere->color;

  V3 v = v3_negate(D);
  // v from object to camera = -D from camera to object
  /* float light = ComputeLighting(P,N,v,closestSphere->specular, spheres, sphereCount, lights, lightCount); */  
  
  float light = ComputeLightingBatch ( P,  N, v, closestSphere->specular,
				       spheres,
				       // t_min_2, t_max_2, recursion_depth,
				       sphereBuffer,
				       lightBuffer
				       ); 


  local_color.x *= light;
  local_color.y *= light;
  local_color.z *= light;

  float reflective = closestSphere->reflective;
  if ( recursion_depth <= 0 || reflective <=0 ){
    return local_color;
  }

  // -D
  V3 R = {0};
  ReflectRay(N,v,&R);
  /* V3 reflected_color = traceRay(P, R, */
  /* 				EPSILON, BIG_NUMBER, */
  /* 				recursion_depth-1, */
  /* 				spheres, sphereCount, */
  /* 				lights, lightCount); */


  // todo: consider getting read of stack allocation?
  float x_buffer[1];
  float y_buffer[1];
  float z_buffer[1];  
  DirectionBuffer recursive_directions = {0};
  recursive_directions.count = 1;
  recursive_directions.x = x_buffer;
  recursive_directions.y = y_buffer;
  recursive_directions.z = z_buffer;
  x_buffer[0] = R.x;
  y_buffer[0] = R.y;
  z_buffer[0] = R.z;  
  V3 reflected_color =
    traceRayBatch(
		  P, R,
		  EPSILON, BIG_NUMBER,
		  spheres,  sphereCount,
		  lights,  lightCount,
		  P,
		  recursive_directions,
		  // tod:o 1 at a time? 
		  0,
		  // todo: 1 at a time? 
		  1,
		   
		  // EPSILON, BIG_NUMBER,
		  recursion_depth-1,
		  sphereBuffer,
		  lightBuffer
		  );

  
  V3 result;
  result.x = local_color.x*(1-reflective) + reflected_color.x*reflective;
  result.y = local_color.y*(1-reflective) + reflected_color.y*reflective;
  result.z = local_color.z*(1-reflective) + reflected_color.z*reflective;
  
  return result;
}
#endif

#ifdef SIMD
V3 traceRayBatchDepth(
		   V3 O, float t_min, float t_max, 
		   const Sphere* spheres,		  
		   const DirectionBuffer directionBuffer,
		   // todo: propper handling
		   const size_t startAt, 
		   const SphereBuffer sphereBuffer
		   // todo: consider
		   //		   ,ColorBuffer* const result
		   ){
  const Sphere *closestSphere = NULL;

  RaySphereIntersection intersection = intersectRaySphereBatched(O,
								 directionBuffer,
								 startAt,
								 sphereBuffer,
								 t_min,  t_max,
								 spheres);    
  closestSphere = intersection.sphere;

  if( closestSphere == NULL ){
    return DEFAULT_COLOR;
  } 

  return closestSphere->color;
}
#endif

void setPixelTexture(float x, float y, V3 color, Buffer *buffer) {
  int byteOffset = (x + buffer->width * y) * 3;
  // potential branchless operation
  // clamp [0, 255]
  buffer->start[byteOffset + 0] =
      (unsigned char)fmaxf(0.0, fminf(color.x, 255.0));
  buffer->start[byteOffset + 1] =
      (unsigned char)fmaxf(0.0, fminf(color.y, 255.0));
  buffer->start[byteOffset + 2] =
      (unsigned char)fmaxf(0.0, fminf(color.z, 255.0));
}


void setPixelCanvas(float x, float y, V3 color, Buffer *buffer) {
  // in x - in Canvas space - w/2 to w/2
  // out x - texture coords  0 to w

  // in y - in Canvas space  [h/2 (top) , -h/2(bot)]
  // by - HEIGHT/2   [ 0 , -h]
  // and *-1 [0, h] according to texture space
  setPixelTexture(x + (buffer->width) / 2, -(y - (buffer->height) / 2), color,
                  buffer);
}

void packSphereBuffer(SphereBuffer* sphereBuffer, int sphereCount, Sphere* restrict spheres){
  // todo: 4 floats for now, but consider more
  int paddedSphereCount = ((sphereCount +3)/4)*4;
  sphereBuffer->x = calloc(sizeof(float)*paddedSphereCount,sizeof(char));
  sphereBuffer->y = calloc(sizeof(float)*paddedSphereCount,sizeof(char));
  sphereBuffer->z = calloc(sizeof(float)*paddedSphereCount,sizeof(char));
  sphereBuffer->r = calloc(sizeof(float)*paddedSphereCount,sizeof(char));
  sphereBuffer->g = calloc(sizeof(float)*paddedSphereCount,sizeof(char));
  sphereBuffer->b = calloc(sizeof(float)*paddedSphereCount,sizeof(char));
  sphereBuffer->specular = calloc(sizeof(float)*paddedSphereCount,sizeof(char));
  sphereBuffer->reflective = calloc(sizeof(float)*paddedSphereCount,sizeof(char));
  sphereBuffer->rr = calloc(sizeof(float)*paddedSphereCount,sizeof(char));
  sphereBuffer->count = sphereCount;
  for(int i =0; i< sphereCount; i++ ){
    Sphere s = spheres[i];

    sphereBuffer->x[i] = s.position.x;
    sphereBuffer->y[i] = s.position.y;
    sphereBuffer->z[i] = s.position.z;

    const float r = s.radius;
    sphereBuffer->rr[i] = r*r;
    
    sphereBuffer->r[i] = s.color.x;
    sphereBuffer->g[i] = s.color.y;
    sphereBuffer->b[i] = s.color.z;

    sphereBuffer->specular[i] = s.specular;
    sphereBuffer->reflective[i] = s.reflective;    
  }
}

void freeSphereBuffer(SphereBuffer* buffer){
  free(buffer->x);
  free(buffer->y);
  free(buffer->z);
  free(buffer->r);
  free(buffer->g);
  free(buffer->b);
  free(buffer->specular);
  free(buffer->reflective);
  free(buffer->rr);
}


void packLightBuffer(LightBuffer* lightBuffer, int lightCount, Light* restrict lights){
  size_t ambient = 0, point = 0, dir = 0;
  for (int i = 0; i < lightCount; i++) {
    switch (lights[i].type) {
    case LIGHT_AMBIENT: ambient++; break;
    case LIGHT_POINT: point++; break;
    case LIGHT_DIRECTIONAL: dir++; break;
    }
  }

  // todo: 4 floats for now, but consider more
  int paddedAmbient = ((ambient +3)/4)*4;  
  lightBuffer->ambient_count = ambient;
  // note calloc, making sure no junk light remains
  lightBuffer->ambient_intensity = calloc(paddedAmbient,sizeof(float));

  // todo: 4 floats for now, but consider more
  int paddedPoint = ((point +3)/4)*4;  
  lightBuffer->point_count = point;

  // note calloc, junk in positions lead to infinity in dot
  // and 0*inifnity as a intensity
  lightBuffer->point_x = calloc(paddedPoint, sizeof(float));
  lightBuffer->point_y = calloc(paddedPoint, sizeof(float));
  lightBuffer->point_z = calloc(paddedPoint, sizeof(float));
  
  // note calloc, making sure no junk light remains
  lightBuffer->point_intensity = calloc(paddedPoint,sizeof(float));

  // todo: 4 floats for now, but consider more
  int paddedDir = ((dir +3)/4)*4;  
  lightBuffer->dir_count = dir;
  // note calloc, junk in positions lead to infinity in dot
  // and 0*inifnity as a intensity
  lightBuffer->dir_x = calloc(paddedDir, sizeof(float));
  lightBuffer->dir_y = calloc(paddedDir, sizeof(float));
  lightBuffer->dir_z = calloc(paddedDir, sizeof(float));
  // note calloc, making sure no junk light remains
  lightBuffer->dir_intensity = calloc(paddedDir,sizeof(float));

  size_t ambient_idx = 0, point_idx = 0, dir_idx = 0;
  for (int i=0; i< lightCount; i++){
    const Light l = lights[i];
    
    switch (l.type){
    case LIGHT_AMBIENT: {
      lightBuffer->ambient_intensity[ambient_idx] = l.intensity;
      ambient_idx ++;
      break;
    }
    case LIGHT_POINT: {
      lightBuffer->point_intensity[point_idx] = l.intensity;
      lightBuffer->point_x[point_idx] = l.position.x;
      lightBuffer->point_y[point_idx] = l.position.y;
      lightBuffer->point_z[point_idx] = l.position.z;
      point_idx ++;
      break;
    }
    case LIGHT_DIRECTIONAL: {      
      lightBuffer->dir_x[dir_idx] = l.position.x;
      lightBuffer->dir_y[dir_idx] = l.position.y;
      lightBuffer->dir_z[dir_idx] = l.position.z;
      lightBuffer->dir_intensity[dir_idx] = l.intensity;
      dir_idx ++;
      break;
    }
    default: break;
    }
  }
}

void freeLightBuffer(LightBuffer* buffer){
  free(buffer->ambient_intensity);

  free(buffer->point_x);
  free(buffer->point_y);
  free(buffer->point_z);
  free(buffer->point_intensity);

  free(buffer->dir_x);
  free(buffer->dir_y);
  free(buffer->dir_z);
  free(buffer->dir_intensity);
}

void packDirections( DirectionBuffer* directionsBuffer,
		     Camera camera, int width, int height, V3 actualUp,
		     Region region, V3 right){
  V3 viewportSize = camera.viewportSize;
  float projectionPlane = camera.projectionPlane;
  V3 cameraDirection = camera.direction;

  float normWidth = viewportSize.x / width;
  float normHeight = viewportSize.y / height;  
  float cameraDirectionXprojectionPlaneX = cameraDirection.x * projectionPlane;
  float cameraDirectionXprojectionPlaneY = cameraDirection.y * projectionPlane;
  float cameraDirectionXprojectionPlaneZ = cameraDirection.z * projectionPlane;

  int topEdge = region.top;
  int bottomEdge = region.bot;

  int leftEdge = region.left;
  int righEdge = region.right;

  // 640*480 307'200
  int pixelCount = ((abs(topEdge) + abs(bottomEdge)) * (abs(leftEdge)+abs(righEdge) ) ) ;
  
  directionsBuffer->count = pixelCount;
  directionsBuffer->x = calloc(sizeof(float)*pixelCount,sizeof(char));
  directionsBuffer->y = calloc(sizeof(float)*pixelCount,sizeof(char));
  directionsBuffer->z = calloc(sizeof(float)*pixelCount,sizeof(char));

  // todo: consider faield allocation 
  // todo: consider alligned alocations
  /* #ifdef __AVX2__ */
  /* #define SIMD_ALIGNMENT 32  // AVX2 needs 32-byte alignment */
  /* #elif ____ */
  /* #define SIMD_ALIGNMENT 16  // SSE needs 16-byte alignment */
  /* #else */
  /* #define SIMD_ALIGNMENT 8   // Default */
  /* #endif */

  /*   // Allocate aligned memory for faster SIMD loads */
  /*   directionsBuffer->x = (float*)aligned_alloc(SIMD_ALIGNMENT,  */
  /* 					 sizeof(float) * pixelCount); */
  /*   directionsBuffer->y = (float*)aligned_alloc(SIMD_ALIGNMENT,  */
  /* 					 sizeof(float) * pixelCount); */
  /*   directionsBuffer->z = (float*)aligned_alloc(SIMD_ALIGNMENT,  */
  /* 					 sizeof(float_t}) * pixelCount); */

  for (int screeenY = topEdge, pixelIndex = 0; screeenY > bottomEdge; screeenY--) {
    const float viewportY = screeenY * normHeight;
    const float baseX = cameraDirectionXprojectionPlaneX + actualUp.x * viewportY;
    const float baseY = cameraDirectionXprojectionPlaneY + actualUp.y * viewportY;
    const float baseZ = cameraDirectionXprojectionPlaneZ + actualUp.z * viewportY;
    
    for (int screenX = leftEdge; screenX < righEdge; screenX++) {
      const float viewportX = screenX * normWidth;      
      float x = baseX + right.x * viewportX;
      float y = baseY + right.y * viewportX;
      float z = baseZ + right.z * viewportX;

      float dirLen = sqrtf(x*x + y*y + z*z);
      float invDirLen = 1/dirLen;
      if (dirLen > 0) {
        x *= invDirLen;
        y *= invDirLen;
        z *= invDirLen;
      }

      directionsBuffer->x[pixelIndex] = x;
      directionsBuffer->y[pixelIndex] = y;
      directionsBuffer->z[pixelIndex] = z;
      pixelIndex++;
    }
  }  
}

void freeDirectionBuffer(DirectionBuffer* buffer){
  free(buffer->x);
  free(buffer->y);
  free(buffer->z);
}

void initializeIntermediateBuffer(Buffer* template, Buffer* target){
  target->width = template->width;
  target->height = template->height;
  target->size = target->width * target->height *3; // RGB
  target->start = calloc( target->width * target->height *3, sizeof(char));
}

void freeIntermediateBuffer(Buffer* buffer){
  free(buffer->start);
}

#ifdef WAVEFRONT
// todo: relocate
#include <stdint.h>
typedef struct {
    V3       origin;          
    V3       dir;             
    V3       throughput;      // (1 - reflective) 
    V3       result;
    uint32_t pixelIndex;
    int32_t  remaining_depth;
} RayState;
#endif

#include <windows.h>

void fillRegion
( Region region, Camera camera,
  Buffer buffer,PixelLayout layout,
  float t_min, float t_max, int recursion_depth,
  Sphere* restrict spheres, int sphereCount,
  Light* restrict lights, int lightCount)
{  
  V3 origin = camera.position;
  V3 cameraDirection = camera.direction;
  int targetBufferColorComponents = layout.components;

  int width = buffer.width;
  int height = buffer.height;

  unsigned char* bufferStart = buffer.start;
  Buffer frameBuffer = {0};
  initializeIntermediateBuffer(&buffer, &frameBuffer);
  

  // Create a right vector (perpendicular to camera direction)
  // Assuming Y is up
  V3 up = {0, 1, 0};
  V3 right = {0};

  right.x = up.y * cameraDirection.z - up.z * cameraDirection.y;
  right.y = up.z * cameraDirection.x - up.x * cameraDirection.z;
  right.z = up.x * cameraDirection.y - up.y * cameraDirection.x;
  
  float rightLen = sqrtf(right.x*right.x + right.y*right.y + right.z*right.z);
  if (rightLen > 0) {
    right.x /= rightLen;
    right.y /= rightLen;
    right.z /= rightLen;
  }
  
  V3 actualUp = {0};
  actualUp.x = cameraDirection.y * right.z - cameraDirection.z * right.y;
  actualUp.y = cameraDirection.z * right.x - cameraDirection.x * right.z;
  actualUp.z = cameraDirection.x * right.y - cameraDirection.y * right.x;

  LightBuffer lightBuffer ={0};
  packLightBuffer(&lightBuffer, lightCount, lights);

  // todo: remove
  // scalar depends on original sphere array
  for( int i=0; i< sphereCount; i++){
    float r = spheres[i].radius;
    spheres[i]._rr = r*r;
  }
  
  SphereBuffer sphereBuffer ={0};
  packSphereBuffer(&sphereBuffer, sphereCount, spheres);

  DirectionBuffer directionsBuffer = {0};
  packDirections(&directionsBuffer, camera, width, height, actualUp, region, right);
  
  size_t pixelCount = directionsBuffer.count;

#ifdef WAVEFRONT
  // todo: condider smaller frame ?  
  size_t allocated = sizeof(RayState) * pixelCount;
  RayState *front = malloc(allocated);
  RayState *back = malloc(allocated);
  RayState *tmp = NULL;

  // populate front with default screen data
  V3 viewportSize = camera.viewportSize;
  float projectionPlane = camera.projectionPlane;

  float normWidth = viewportSize.x / width;
  float normHeight = viewportSize.y / height;
  float cameraDirectionXprojectionPlaneX = cameraDirection.x * projectionPlane;
  float cameraDirectionXprojectionPlaneY = cameraDirection.y * projectionPlane;
  float cameraDirectionXprojectionPlaneZ = cameraDirection.z * projectionPlane;

  int topEdge = region.top;
  int bottomEdge = region.bot;

  int leftEdge = region.left;
  int righEdge = region.right;

  int frontRays = ((abs(topEdge) + abs(bottomEdge)) * (abs(leftEdge)+abs(righEdge) ) ) ;
  int backRays = 0;

  for (int screeenY = topEdge, pixelIndex = 0; screeenY > bottomEdge; screeenY--) {
    const float viewportY = screeenY * normHeight;
    const float baseX = cameraDirectionXprojectionPlaneX + actualUp.x * viewportY;
    const float baseY = cameraDirectionXprojectionPlaneY + actualUp.y * viewportY;
    const float baseZ = cameraDirectionXprojectionPlaneZ + actualUp.z * viewportY;
    
    for (int screenX = leftEdge; screenX < righEdge; screenX++) {
      const float viewportX = screenX * normWidth;
      float x = baseX + right.x * viewportX;
      float y = baseY + right.y * viewportX;
      float z = baseZ + right.z * viewportX;

      float dirLen = sqrtf(x*x + y*y + z*z);
      float invDirLen = 1/dirLen;
      if (dirLen > 0) {
	x *= invDirLen;
	y *= invDirLen;
	z *= invDirLen;
      }

      front[pixelIndex] = (RayState){
	.origin = origin,
	.dir = {x,y,z},
	.throughput = {1.0f, 1.0f, 1.0f},
	.result = {0},
	.pixelIndex = pixelIndex,
	.remaining_depth = recursion_depth,
      };
      pixelIndex++ ;
    }
  }

  RayState* ray;
  V3 O;
  V3 D;

  while (frontRays > 0)
    {
      for( int i=0; i < frontRays; i++){
	ray = front+i;
	O = ray->origin;
	D = ray->dir;

	// intersectRaySphereClosest
	float closest_t = BIG_NUMBER;
	const Sphere* closest_sphere = NULL;
	RaySphereIntersection hit;
	for ( int i=0; i< sphereCount; i++){
	  const Sphere* sphere = spheres+i;
	
	  // intersectRaySphere
	  float rr = sphere->_rr;
	  const float cx = sphere->position.x;
	  const float cy = sphere->position.y;
	  const float cz = sphere->position.z;
	  const float ocx = O.x - cx;
	  const float ocy = O.y - cy;
	  const float ocz = O.z - cz;
  
	  const float dx = D.x,
	    dy = D.y,
	    dz = D.z;
	  const float a = dx*dx + dy*dy + dz*dz;
	  const float b = 2.0f * (ocx*dx + ocy*dy + ocz*dz);
	  const float c = ocx*ocx + ocy*ocy + ocz*ocz - rr;
  
	  float discriminant = b*b - 4*a*c;
	  if( discriminant >= 0 ) {
	    const float sqrtDiscriminant = sqrtf(discriminant);
	    const float inv_2a = 1.0f / ( 2.0f * a);
	    const float center = -b * inv_2a;
	    const float offset = sqrtDiscriminant * inv_2a;
	    hit.t1 = center + offset;
	    hit.t2 = center - offset;

	    
	    if( hit.t1 > t_min && hit.t1 < t_max && hit.t1 < closest_t){
	      closest_t = hit.t1;
	      closest_sphere = sphere;
	    }

	    if( hit.t2 > t_min && hit.t2 < t_max && hit.t2 < closest_t){
	      closest_t = hit.t2;
	      closest_sphere = sphere;
	    }

	  }
	  // intersectRaySphere
	}
	// intersectRaySphereClosest
   
	V3 throughput = ray->throughput;
	if( closest_sphere == NULL ){
	  // todo: cleanup
	  ray->result.x += throughput.x * DEFAULT_COLOR.x;
	  ray->result.y += throughput.y * DEFAULT_COLOR.y;
	  ray->result.z += throughput.z * DEFAULT_COLOR.z;
      
	  ray->remaining_depth = 0;
	  const int byteOffset = ray->pixelIndex * 3;
	  frameBuffer.start[byteOffset + 0] =
	    (unsigned char)(ray->result.x > 255.0f ? 255.0f : (ray->result.x < 0.0f ? 0.0f : ray->result.x));
	  frameBuffer.start[byteOffset + 1] =
	    (unsigned char)(ray->result.y > 255.0f ? 255.0f : (ray->result.y < 0.0f ? 0.0f : ray->result.y));
	  frameBuffer.start[byteOffset + 2] =
	    (unsigned char)(ray->result.z > 255.0f ? 255.0f : (ray->result.z < 0.0f ? 0.0f : ray->result.z));
	  continue;
	}

	if( lightCount == 0 ){
	  // todo: cleanup
	  ray->result = closest_sphere->color;
	  ray->remaining_depth = 0;
	  const int byteOffset = ray->pixelIndex * 3;
	  frameBuffer.start[byteOffset + 0] =
	    (unsigned char)(ray->result.x > 255.0f ? 255.0f : (ray->result.x < 0.0f ? 0.0f : ray->result.x));
	  frameBuffer.start[byteOffset + 1] =
	    (unsigned char)(ray->result.y > 255.0f ? 255.0f : (ray->result.y < 0.0f ? 0.0f : ray->result.y));
	  frameBuffer.start[byteOffset + 2] =
	    (unsigned char)(ray->result.z > 255.0f ? 255.0f : (ray->result.z < 0.0f ? 0.0f : ray->result.z));
	  continue;
	}

	// todo: lit conversion
	V3 P;
	P.x = O.x + closest_t * D.x;
	P.y = O.y + closest_t * D.y;
	P.z = O.z + closest_t * D.z;

	V3 N;
	N.x = P.x - closest_sphere->position.x;
	N.y = P.y - closest_sphere->position.y;
	N.z = P.z - closest_sphere->position.z;;

	V3 local_color = closest_sphere->color;

	V3 v = v3_negate(D);
	/* // v from object to camera = -D from camera to object */
	//todo: very heavy method
	float light = ComputeLighting(P,N,v,closest_sphere->specular, spheres, sphereCount, lights, lightCount);

	local_color.x *= light;
	local_color.y *= light;
	local_color.z *= light;

	float reflective = closest_sphere->reflective;
	int can_continue = (ray->remaining_depth > 0) && (reflective > 0.0f);
	float k = can_continue ? (1.0f - reflective) : 1.0f;

	ray->result.x += throughput.x * local_color.x * k;
	ray->result.y += throughput.y * local_color.y * k;
	ray->result.z += throughput.z * local_color.z * k;
	
	if ( ray->remaining_depth <= 0 || reflective <=0 ){
	  ray->remaining_depth = 0;
	  // todo: cleanup  
	  const int byteOffset = ray->pixelIndex * 3;      
	  frameBuffer.start[byteOffset + 0] =
	    (unsigned char)(ray->result.x > 255.0f ?
			    255.0f :
			    (ray->result.x < 0.0f ? 0.0f : ray->result.x));
	  frameBuffer.start[byteOffset + 1] =
	    (unsigned char)(ray->result.y > 255.0f ?
			    255.0f :
			    (ray->result.y < 0.0f ? 0.0f : ray->result.y));
	  frameBuffer.start[byteOffset + 2] =
	    (unsigned char)(ray->result.z > 255.0f ?
			    255.0f :
			    (ray->result.z < 0.0f ? 0.0f : ray->result.z));
	  continue;
	}
     
	/* // -D */
	V3 R = {0};
	ReflectRay(N,v,&R);

	RayState *child = back + backRays;
	*child = *ray;
	child->origin = P;
	child->dir = R;
	child->remaining_depth--;
	child->throughput = throughput;
	v3_scale(&child->throughput, reflective) ;
	backRays++;    
      }
  
      frontRays = backRays;
      backRays = 0;
      tmp = front;
      front = back;
      back = tmp;
      tmp = NULL;
    }
#endif

#if defined(SCALAR) || defined(SIMD)
  V3 color = {0};
#endif
  
  for ( size_t index = 0; index< pixelCount; index++){
#ifdef SCALAR
    color = traceRay(origin,
		     (V3){directionsBuffer.x[index], directionsBuffer.y[index], directionsBuffer.z[index]},
		     t_min, t_max, recursion_depth,
		     spheres,  sphereCount,
		     lights, lightCount);    
#endif

#ifdef SIMD
    color = traceRayBatch(
			  origin,
			  (V3){directionsBuffer.x[index], directionsBuffer.y[index], directionsBuffer.z[index]},
			  t_min, t_max,
			  spheres,  sphereCount,
			  lights, lightCount,

			  origin,
			  directionsBuffer,
			  index, ////const  size_t startAt, // directions offset
			  1, //const size_t batchSize,
			  recursion_depth,
			  sphereBuffer,
			  lightBuffer);
#endif


#ifndef WAVEFRONT
    const int byteOffset = index * 3;
    // todo:  check if this should be plain number or normalized and re-normalized in byte
    frameBuffer.start[byteOffset + 0] =
      (unsigned char)(color.x > 255.0f ? 255.0f : (color.x < 0.0f ? 0.0f : color.x));
    frameBuffer.start[byteOffset + 1] =
      (unsigned char)(color.y > 255.0f ? 255.0f : (color.y < 0.0f ? 0.0f : color.y));
    frameBuffer.start[byteOffset + 2] =
      (unsigned char)(color.z > 255.0f ? 255.0f : (color.z < 0.0f ? 0.0f : color.z));
#endif
  }

  swizzle( frameBuffer.start, bufferStart,
	   pixelCount, targetBufferColorComponents,
	   layout);
  
  // todo: consider using pthreads
  // for omp paste -fopenmp in gcc compile line
  // #pragma omp parallel for
  
  freeSphereBuffer(&sphereBuffer);
  freeLightBuffer(&lightBuffer);
  freeDirectionBuffer(&directionsBuffer);
  freeIntermediateBuffer(&frameBuffer);
}

void fillRegionDepth
( Region region, Camera camera,
  Buffer buffer,PixelLayout layout,
  float t_min, float t_max, int recursion_depth,
  Sphere* restrict spheres, int sphereCount,
  Light* restrict lights, int lightCount)
{

  // unused, depth cast returns first target hit
  (void)recursion_depth;
  
  V3 origin = camera.position;
  (void)origin;
  (void)t_min;
  (void)t_max;
  V3 cameraDirection = camera.direction;
  int targetBufferColorComponents = layout.components;

  int width = buffer.width;
  int height = buffer.height;

  unsigned char* bufferStart = buffer.start;
  Buffer frameBuffer = {0};
  initializeIntermediateBuffer(&buffer, &frameBuffer);
  
  // Create a right vector (perpendicular to camera direction)
  // Assuming Y is up
  V3 up = {0, 1, 0};
  V3 right = {0};

  right.x = up.y * cameraDirection.z - up.z * cameraDirection.y;
  right.y = up.z * cameraDirection.x - up.x * cameraDirection.z;
  right.z = up.x * cameraDirection.y - up.y * cameraDirection.x;
  
  float rightLen = sqrtf(right.x*right.x + right.y*right.y + right.z*right.z);
  if (rightLen > 0) {
    right.x /= rightLen;
    right.y /= rightLen;
    right.z /= rightLen;
  }
  
  V3 actualUp = {0};
  actualUp.x = cameraDirection.y * right.z - cameraDirection.z * right.y;
  actualUp.y = cameraDirection.z * right.x - cameraDirection.x * right.z;
  actualUp.z = cameraDirection.x * right.y - cameraDirection.y * right.x;

  LightBuffer lightBuffer ={0};
  packLightBuffer(&lightBuffer, lightCount, lights);

  // todo: remove
  for( int i=0; i< sphereCount; i++){
    float r = spheres[i].radius;
    spheres[i]._rr = r*r;
  }

  SphereBuffer sphereBuffer ={0};
  packSphereBuffer(&sphereBuffer, sphereCount, spheres);

  DirectionBuffer directionsBuffer = {0};
  packDirections(&directionsBuffer, camera, width, height, actualUp, region, right);


   size_t pixelCount = directionsBuffer.count;
  // scalar 21-22 fps  0.044s
  // simd  17.5-16 fps 0.056s / 19.4-19.5 fps 0.051 / 16.05  / 14.5
  
#ifdef SCALAR
  traceRayDepthPass( origin, &directionsBuffer,
			 t_min, t_max,
			 recursion_depth,
			 spheres, sphereCount,
			 lights, lightCount,
			 frameBuffer.start
			 );

#endif     
#ifdef SIMD
  V3 color = {0};
  V3 defaultcolor =(V3){0.0f,0.0f,0.0f};
    for ( size_t index = 0; index< pixelCount; index++){
      RaySphereIntersection intersection = intersectRaySphereBatched(origin,
								     directionsBuffer,
								     index,//startAt,
								     sphereBuffer,
								     t_min,  t_max,
								     spheres);

      color = intersection.sphere ? intersection.sphere->color :  defaultcolor;

      /* targetBufferColorComponents; */
      const int byteOffset = index * 3;
      // todo: check if this should be plain number or normalized and re-normalized in byte
      frameBuffer.start[byteOffset + 0] =
	(unsigned char)(color.x > 255.0f ? 255.0f : (color.x < 0.0f ? 0.0f : color.x));
      frameBuffer.start[byteOffset + 1] =
	(unsigned char)(color.y > 255.0f ? 255.0f : (color.y < 0.0f ? 0.0f : color.y));
      frameBuffer.start[byteOffset + 2] =
	(unsigned char)(color.z > 255.0f ? 255.0f : (color.z < 0.0f ? 0.0f : color.z));

    }
#endif
  
    swizzle( frameBuffer.start, bufferStart,
	     pixelCount, targetBufferColorComponents,
	     layout);
    
  // todo: consider using pthreads
  // for omp paste -fopenmp in gcc compile line
  // #pragma omp parallel for
  
  freeSphereBuffer(&sphereBuffer);
  freeLightBuffer(&lightBuffer);
  freeDirectionBuffer(&directionsBuffer);
  freeIntermediateBuffer(&frameBuffer);
}

#endif
