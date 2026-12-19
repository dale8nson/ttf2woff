//
//  main.c
//  ttf2woff
//
//  Created by Dale Hutchinson on 25/2/2025.
//

#include <dirent.h>
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <woff2/encode.h>

void re_err(const char *pre, int err_no, regex_t *re) {

  char *msg_buf = (char *)malloc(sizeof(char) * 256);
  size_t msg_len = regerror(err_no, re, msg_buf, 256);
  if (msg_len < 256)
    printf("%s: %s\n", pre, msg_buf);
  free(msg_buf);
}

char **re_match(const char *re, const char *subj) {
  regex_t *regex = (regex_t *)malloc(sizeof(regex_t));
  int error = regcomp(regex, re, REG_EXTENDED);
  if (error) {
    re_err("Compile error: ", error, regex);
    return nullptr;
  }

  const size_t nmatch = 255;
  regmatch_t *pmatch = (regmatch_t *)calloc(nmatch, sizeof(regmatch_t) + 1);
  error = regexec(regex, subj, nmatch, pmatch, 0);
  if (error) {
    re_err("Match error: ", error, regex);
    return nullptr;
  }

  char **matches = (char **)malloc(sizeof(char *) * nmatch);

  size_t j;
  for (j = 0; pmatch[j].rm_so > 0; ++j) {

    size_t so = pmatch[j].rm_so;
    size_t eo = pmatch[j].rm_eo;

    size_t match_str_len = eo - so + 1;
    if (match_str_len > 0) {
      char *match_str = (char *)malloc(sizeof(char) * match_str_len);

      for (size_t i = 0; i < match_str_len; ++i) {
        match_str[i] = subj[i + so];
      }
      match_str[match_str_len] = '\n';

      matches[j] = (char *)malloc(sizeof(char) * match_str_len);
      snprintf(matches[j], match_str_len, "%s", match_str);
      printf("%s\n", matches[j]);
      free(match_str);
    }
  }

  matches[j] = nullptr;

  free(pmatch);
  regfree(regex);

  return matches;
}

void free_matches(char *matches[256]) {
  for (size_t i = 0; matches[i]; ++i) {
    free(matches[i]);
  }
  free(matches);
}

size_t index(const char *str, const char *o) {
  size_t i = 0;
  while (&str[i] != o && i < strlen(str)) ++i;
  if(i < strlen(str)) return i;
  return 0;
}

int main(int argc, const char *argv[]) {
//  printf("argc: %d\n", argc);
  const char *input = argv[1];
  const char *output = argv[2];

  char **matches = (re_match("/(\\*(\\.\\*)?)$", input));

  if (matches) {
    const char *k = strrchr(input, '/');
    
    char *dir_str = (char *)malloc(sizeof(char) * index(input, k));
    strncpy(dir_str, input, index(input, k));
//    printf("dir_str: %s\n", dir_str);

    DIR *src_dir = opendir(dir_str);
    if (!src_dir) {
      printf("error: %s\n", strerror(errno));
      return errno;
    }
    for (dirent *dirent = readdir(src_dir); dirent; dirent = readdir(src_dir)) {
      char *filename = dirent->d_name;
      size_t filename_len = strlen(filename);

      if (strncmp(&filename[filename_len - 3], "ttf", 3) == 0) {
        printf("filename: %s\n", filename);
        size_t path_len = (strlen(dir_str) + strlen(filename) + 2);
        char *path = (char *)malloc(sizeof(char) * path_len);
        snprintf(path, path_len, "%s/%s", dir_str, filename);
//        printf("path: %s\n", path);
        FILE *f = fopen(path, "rb");
        if (!f) {
          printf("%s\n", strerror(errno));
          return errno;
        }
        
        struct stat *st = (struct stat *) malloc(sizeof(struct stat));
        stat(path, st);
        size_t sz = st->st_size;
        free(st);

//        size_t sz = 0;
//        while (!feof(f)) {
//          getc(f);
//          sz++;
//        }
//        rewind(f);
        
        size_t woff_sz = woff2::MaxWOFF2CompressedSize(f->_p, sz);
        unsigned char *src_buf = (unsigned char *) malloc(sizeof(unsigned char) * sz);
        size_t i;
        for (i = 0; !feof(f); ++i) {src_buf[i] = (unsigned char) getc(f); }
        uint8_t *dst_buf = (unsigned char *) calloc(woff_sz, sizeof(unsigned char));
        
        woff2::ConvertTTFToWOFF2(src_buf, sz, dst_buf, &woff_sz);
        const char *ext_o = strrchr(filename, '.');
        size_t stem_len = index(filename, ext_o);
        char *filestem = (char *) malloc(sizeof(char) * stem_len + 1);
        strncpy(filestem, filename, stem_len);
//        printf("filestem: %s\n", filestem);
        
        size_t dst_path_len = strlen(output) + strlen(filestem) + strlen(".woff2") + 2;
        char *dst_path = (char *)malloc(sizeof(char) * dst_path_len + 1);
        
        snprintf(dst_path, dst_path_len, "%s/%s.woff2", output, filestem);
//        printf("dst_path: %s\n", dst_path);
        FILE *dst = fopen(dst_path, "wb");
        if (!dst) {
          printf("%s\n", strerror(errno));
          return errno;
        }
        
        for(size_t i = 0; i < woff_sz; i++) putc(dst_buf[i], dst);
        
        fclose(dst);
        free(dst_path);
        free(filestem);
        free(dst_buf);
        free(src_buf);
        fclose(f);
        free(path);
      }
    }

    closedir(src_dir);
    free_matches(matches);
  }

  return 0;
}
