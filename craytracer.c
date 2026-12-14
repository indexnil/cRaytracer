#include <stdio.h>
#include <stdint.h>
#include <math.h>

/*
#define W 640
#define H 480
*/

#define W 640/4
#define H 480/4

#define RAY_STEP 0.1
#define MAX_RAY_STEPS 1000
#define SCENE_OBJECT_COUNT 1

typedef enum {
    SPHERE,
    CUBE,
} shape_t;

typedef struct {
    float x;
    float y;
    float z;
} vector3d_t;

typedef struct {
    uint32_t radius;
    vector3d_t position;
} sphere_t;

typedef struct {
    vector3d_t position;
    vector3d_t size;
} cube_t;

typedef struct {
    shape_t shape;
    void* shape_data;
} object_t;

static unsigned char img[H][W][3];

static object_t scene[SCENE_OBJECT_COUNT];

static vector3d_t view_position = {0, 0, 10};
static vector3d_t view_forward = {0, 0, -1};
static vector3d_t Y_AXIS = {0, 1, 0};

float length(vector3d_t* v){
    return sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
}

vector3d_t cross(vector3d_t* a, vector3d_t* b){
    return (vector3d_t){
        a->y * b->z - a->z * b->y, 
        a->z * b->x - a->x * b->z, 
        a->x * b->y - a->y * b->x
    };
}

void normalize(vector3d_t v){
    float l = length(&v);
    v.x = v.x / l;
    v.y = v.y / l;
    v.z = v.z / l;
}

vector3d_t add(vector3d_t* a, vector3d_t* b){
    return (vector3d_t){
        a->x + b->x,
        a->y + b->y,
        a->z + b->z
    };
}

vector3d_t sub(vector3d_t* a, vector3d_t* b){
    return (vector3d_t){
        a->x - b->x,
        a->y - b->y,
        a->z - b->z
    };
}

vector3d_t scale(vector3d_t* a, float scalar){
    return (vector3d_t){
        a->x * scalar,
        a->y * scalar,
        a->z * scalar
    };
}

bool in_bounds(vector3d_t corner, vector3d_t size, vector3d_t point){
    return (point.x > corner.x && point.x < corner.x + size.x)
        && (point.y > corner.y && point.y < corner.y + size.y)
        && (point.z > corner.z && point.z < corner.z + size.z);
}

void print_vector3(vector3d_t* v){
    printf("(%f, %f, %f)", v->x, v->y, v->z);
}

int render(){

    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            vector3d_t left = cross(&Y_AXIS, &view_forward);
            normalize(left);

            vector3d_t left_offset = scale(&left, x-W/2);
            vector3d_t vertical_offset = scale(&Y_AXIS, H/2-y);
            vector3d_t pixel_offset = add(&vertical_offset, &left_offset);
            vector3d_t pixel_pos = add(&view_position, &pixel_offset);

            bool ray_hit = false;
            uint32_t step_count = 0;

            vector3d_t forward_step = scale(&view_forward, RAY_STEP);
            while (!ray_hit && step_count < MAX_RAY_STEPS) {
                pixel_pos = add(&pixel_pos, &forward_step);
                step_count++;

                for (uint8_t i = 0; i < SCENE_OBJECT_COUNT; i++){
                    object_t* object = &scene[i];

                    if (object->shape == SPHERE){
                        sphere_t* shape_data = object->shape_data;
                        vector3d_t offset = sub(&pixel_pos, &shape_data->position);
                        //printf("Position: ");
                        //print_vector3(&pixel_pos);
                        //printf(" Distance: %f\n", length(&offset));
                        if (length(&offset) < shape_data->radius){
                            ray_hit = true;
                            break;
                        }
                    } else if (object->shape == CUBE){
                        cube_t* shape_data = object->shape_data;

                        if (in_bounds(shape_data->position, shape_data->size, pixel_pos)){
                            ray_hit = true;
                            break;
                        }
                    }
                }
            }

            if (ray_hit) {
                img[y][x][0] = 0;
                img[y][x][1] = 255;
                img[y][x][2] = 0;
            } else {
                img[y][x][0] = 0;
                img[y][x][1] = 0;
                img[y][x][2] = 0;
            }

            //img[y][x][0] = (unsigned char)(255 * x / (W - 1)); // R left→right
            //img[y][x][1] = (unsigned char)(255 * y / (H - 1)); // G top→bottom
            //img[y][x][2] = 64;                                 // B constant
        }
    }

    FILE *f = fopen("out.ppm", "wb");
    if (!f) { perror("fopen"); return 1; }
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    fwrite(img, 1, sizeof img, f);
    fclose(f);

    return 0;
}

int main(void) {

    vector3d_t t = {3, 4, 5};
    printf("Length of 3, 4, 5 = %f\n", length(&t));

    /*
    sphere_t sphere_data = {
        .radius = 10,
        .position = {0, 0, 0},
    };

    scene[0] = (object_t){
        .shape = SPHERE,
        .shape_data = &sphere_data,
    };
    */
    cube_t cube_data = {
        .size = {10, 10, 10},
        .position = {-5, -5, -5},
    };

    scene[0] = (object_t){
        .shape = CUBE,
        .shape_data = &cube_data,
    };

    render();

    return 0;
}