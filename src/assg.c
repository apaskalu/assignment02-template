#include "assg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAX_INT 2147483647
#define MIN_INT -2147483648


typedef struct {
int x, y, w, h;
} Wall;

typedef struct {
Wall *data;
size_t size;
size_t capacity;
} Walls;

int hmax = 0;

void heap_free(MinHeap *heap) {
for (int i = 0; i < heap->size; i++) free(heap->data[i]);
free(heap->data);
heap->data = NULL;
return;
}

void closed_list_free(ClosedList *list) {
for (int i =0; i < list->size; i++)
free(list->data[i]);
free(list->data);
list->data = NULL;
return;
}

int man_wide(int x1, int y1, int x2, int y2) {
int x = x1-x2;
int y = y1-y2;
if (x < 0) x = -x;
if (y < 0) y = -y;
return x + y;
}
Node *create_node(int x, int y, int g, int h, Node *parent) {
Node *node = malloc(sizeof(*node));

if (node == NULL) {
fprintf( stderr, "memory allocation failed\n");
exit(EXIT_FAILURE);
}
node->x = x;
node->y = y;
node->g = g;
node->h = h;
node->f = g+h;
node->parent = parent;
return node;
}

int man(int x1, int y1, int x2, int y2) {
int x = x1-x2;
int y = y1-y2;

if (x < 0) x = -x;
if (y < 0) y = -y;
int distance = x+y;
if (distance > MAX_INT) {
fprintf(stderr, "distance exceeds int range\n");
exit(EXIT_FAILURE);
}
return distance;
}


void heap_init(MinHeap *heap) {
heap->size = 0;
heap->capacity = 16;
heap->data = malloc((size_t)heap->capacity*sizeof(*heap->data));

if (heap->data == NULL) {
fprintf(stderr, "memory allocation failed \n");
exit(EXIT_FAILURE);
}
return;
}

void closed_list_init(ClosedList *list)
{
list->size = 0;
list->capacity = 16;
list->data = malloc((size_t)list->capacity*sizeof(*list->data));

if (list->data == NULL) {
fprintf(stderr, "memory allocation failed\n");
exit(EXIT_FAILURE);
}
return;
}

int weight_cost(int g, int h) {
int weight;
int f;

if (hmax == 0) {
weight = 5;
} else {
weight = (5*hmax-4*h)/hmax;
}

f = g+weight*h;
if (f > MAX_INT) {
fprintf(stderr, "f cost exceeds int range\n");
exit(EXIT_FAILURE);
}
return f;
}

int calc_hmax(int min_x, int min_y, int max_x, int max_y, int end_x, int end_y) {
int distance[4];

distance[0] = man_wide(min_x, min_y, end_x, end_y);
distance[1] = man_wide(max_x, min_y, end_x, end_y);
distance[2] = man_wide(min_x, max_y, end_x, end_y);
distance[3] = man_wide(max_x, max_y, end_x, end_y);

int max = distance[0];
for (int i = 1; i <4; i++) {
if (distance[i] > max) max = distance[i];
}

if ( max > MAX_INT) {
fprintf(stderr, "Hmax out of range\n");
exit(EXIT_FAILURE);
}
return max;
}

bool heap_is_empty(const MinHeap *heap) {
return heap->size ==0;
}

static void *check_realloc(void *ptr, size_t count, size_t item) {
void *p;

if (item != 0 && count > ((size_t)-1)/item) {
fprintf(stderr, "allocation overflow\n");
exit(EXIT_FAILURE);
}
p = realloc(ptr, count*item);
if (p==NULL){
fprintf(stderr, "memory allocation failed\n");
exit(EXIT_FAILURE);
}
return p;
}

int is_before(const Node *a, const Node *b) {
if (a->f != b->f) return a->f < b->f;
if (a->h != b->h) return a->h < b->h;
if (a->x != b->x) return a->x < b->x;
return a->y < b->y;
}

void heapify_up(MinHeap *heap, int index) {
while (index > 0) {
int parent = (index-1)/2;

if (!is_before(heap->data[index], heap->data[parent])) break;

Node *tmp = heap->data[index];
heap->data[index] = heap->data[parent];
heap->data[parent] = tmp;
index = parent;
}
return;
}

void heapify_down(MinHeap *heap, int index) {

for (;;) {
int left = 2*index+1;
int right = 2*index+2;
int min = index;

if (left < heap->size && is_before(heap->data[left], heap->data[min])) min = left;
if (right < heap->size && is_before(heap->data[right], heap->data[min])) min = right;
if (min == index) break;

Node *tmp = heap->data[index];
heap->data[index] = heap->data[min];
heap->data[min] = tmp;
index = min;
}
return;
}

bool closed_list_contains(const ClosedList *list, int x, int y) {
for (int i=0; i<list->size; i++) {
if (list->data[i]->x == x && list->data[i]->y == y) return 1;
}
return 0;
}

int heap_find(const MinHeap *heap, int x, int y) {

for (int i = 0; i < heap->size; i++) {
if (heap->data[i]->x == x && heap->data[i]->y ==y) return i;
}
return -1;
}


void heap_insert(MinHeap *heap, Node *node) {
if (heap->size == heap->capacity) {
if (heap->capacity > MAX_INT/2) {
fprintf(stderr, "heap is too large\n");
exit(EXIT_FAILURE);
}
heap->capacity *= 2;
heap->data = check_realloc(heap->data, (size_t)heap->capacity, sizeof(*heap->data));
}

heap->data[heap->size] = node;
heapify_up(heap, heap->size);
heap->size++;
return;
}

void heap_decrease_key(MinHeap *heap, int index, int new_g, int new_h) {
if (index < 0 || index >= heap->size) return;
heap->data[index]->g = new_g;
heap->data[index]->h = new_h;
heap->data[index]->f = weight_cost(new_g, new_h);
heapify_up(heap,index);
return;
}

Node *heap_extract_min(MinHeap *heap) {

Node *min;
if (heap->size == 0) return NULL;

min = heap->data[0];
heap->size--;

if (heap->size > 0) {
heap->data[0] = heap->data[heap->size];
heapify_down(heap, 0);
}
return min;
}

int read_position(int *x, int *y) {
if (scanf(" ( %d , %d)", x, y) != 2) {
fprintf(stderr, "invalid input\n");
exit(EXIT_FAILURE);
}
return 1;
}

void closed_list_add(ClosedList *list, Node *node) {

if (list->size == list->capacity) {
if (list->capacity > MAX_INT/2) {
fprintf(stderr, "closed list too large\n");
exit(EXIT_FAILURE);
}
list->capacity *= 2;
list->data = check_realloc(list->data, (size_t)list->capacity, sizeof(*list->data));
}
list->data[list->size++] = node;
}

int read_walls(Walls *walls, int *min_x, int *min_y, int *max_x, int *max_y) {

char line[256];
walls->data = NULL;
walls->size = 0;
walls->capacity = 0;

int garb;
while ((garb = getchar()) != '\n' && garb != EOF) {}

for(;;) {
int x, y, w, h;
if (fgets(line, sizeof(line), stdin) == NULL) {
fprintf(stderr, "missing done after wall\n");
exit(EXIT_FAILURE);
}

if (strcmp(line, "done\n") ==0 || strcmp(line, "done\r\n") == 0 || strcmp(line, "done") == 0) break;

if (sscanf(line, " ( %d , %d ) , %d , %d ", &x, &y, &w, &h) != 4 || w < 1 || h < 1) {
fprintf (stderr, "invalid wall input\n");
exit(EXIT_FAILURE);
}

if (walls->size == walls->capacity) {
walls->capacity = walls->capacity == 0 ? 8 : walls->capacity*2;
walls->data = check_realloc(walls->data, walls->capacity, sizeof(*walls->data));
}

walls->data[walls->size++] = (Wall){x,y,w,h};

if (x < *min_x){
*min_x = x;
}
if (y < *min_y) {
*min_y = y;
}

int right = x + w - 1;
int top = y +h - 1;
if (right > *max_x) {
*max_x = right;
}
if (top > *max_y) {
*max_y = top;
}
}
return 1;
}

int is_wall(int x, int y, const Walls *walls) {
for (size_t i=0; i < walls->size; i++) {
const Wall *wall = &walls->data[i];
int right = wall->x + wall->w - 1;
int top = wall->y + wall->h -1;

if (x >= wall->x && x <= right && y >= wall->y && y<=top) return 1;
}
return 0;
}

int inside(int x, int y, int min_x, int min_y, int max_x, int max_y) {
return x >=min_x && x <= max_x && y >= min_y && y <= max_y;
}

int add_neighbour(int x, int y, Node *curr, int end_x, int end_y, int min_x, int min_y, int max_x, int max_y, const Walls *walls, MinHeap *open, ClosedList *closed) {
int new_g, new_h, index;
Node *node;

if (curr->g == MAX_INT) {
fprintf(stderr, "path cost exceeds int range\n");
exit(EXIT_FAILURE);
}
new_g = curr->g +1;

if (!inside(x,y,min_x,min_y,max_x,max_y)) return 0;
if (is_wall(x,y,walls)) return 0;
if (closed_list_contains(closed,x,y)) return 0;

new_h = man(x,y,end_x,end_y);
index = heap_find(open,x,y);

if (index == -1) {
node = create_node(x,y,new_g,new_h,curr);
node->f = weight_cost(new_g,new_h);
heap_insert(open, node);
} else if (new_g < open->data[index]->g) {
open->data[index]->parent = curr;
heap_decrease_key(open, index, new_g, new_h);
}
return 1;
}

int print_path(Node *goal) {
size_t count = 0;
Node *p;

for (p=goal; p!=NULL; p = p->parent) count++;

Node **path = malloc(count * sizeof(*path));
if (path == NULL) {
fprintf(stderr, "memory allocation failed\n");
exit(EXIT_FAILURE);
}

p = goal;
for (size_t i = count; i>0; i--) {
path[i-1] = p;
p = p->parent;
}
printf("Path:\n");
for (size_t i=0;i<count;i++) {
printf("(%d, %d)%s", path[i]->x, path[i]->y, i+1==count ? "\n" : " ");
}
free(path);
return 1;
}

int main(void) {

int x, y, end_x, end_y, min_x, min_y, max_x, max_y;
Node *start;
Node *curr;
Walls walls;
MinHeap open;
ClosedList closed;

printf("Start: ");
read_position(&x, &y);

printf("End: ");
read_position(&end_x, &end_y);

printf("Walls: ");

min_x = max_x = x;
min_y = max_y = y;

if (end_x < min_x) {
min_x = end_x; }
if (end_x > max_x) {
max_x = end_x; }
if (end_y < min_y) {
min_y = end_y; }
if (end_y > max_y) {
max_y = end_y; }

read_walls(&walls, &min_x, &min_y, &max_x, &max_y);


hmax = calc_hmax(min_x, min_y, max_x, max_y, end_x, end_y);

printf("SW corner:\n");
printf("(%d, %d), %d, %d\n", min_x, min_y, max_x-min_x+1, max_y-min_y+1);


heap_init(&open);
closed_list_init(&closed);

start = create_node(x, y, 0, man(x,y,end_x,end_y), NULL);

start->f = weight_cost(start->g, start->h);
heap_insert(&open, start);

printf("Start Search:\n");

while(!heap_is_empty(&open)) {
curr = heap_extract_min(&open);
closed_list_add(&closed, curr);

printf("(%d, %d)\n", curr->x, curr->y);

if (curr->x ==end_x && curr->y == end_y) {
printf("G\n");
print_path(curr);
break;
}

if (curr->x > MIN_INT) add_neighbour(curr->x - 1, curr->y, curr, end_x, end_y, min_x, min_y, max_x, max_y, &walls, &open, &closed);
if (curr->x <  MAX_INT) add_neighbour(curr->x +1, curr->y, curr, end_x, 
end_y, min_x, min_y, max_x, max_y, &walls, &open, &closed);
if (curr->y < MAX_INT) add_neighbour(curr->x, curr->y+1, curr, end_x,
end_y, min_x, min_y, max_x, max_y, &walls, &open, &closed);
if (curr->y >  MIN_INT) add_neighbour(curr->x, curr->y-1, curr, end_x,
end_y, min_x, min_y, max_x, max_y, &walls, &open, &closed);

if (heap_is_empty(&open)) {
printf("F\n");
break;
}
printf("P\n");
}
heap_free(&open);
closed_list_free(&closed);
free(walls.data);
return 0;
}
